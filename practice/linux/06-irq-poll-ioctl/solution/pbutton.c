// SPDX-License-Identifier: GPL-2.0
/*
 * pbutton (model solution) - button PB1 as an event device: interrupt,
 * debounce, event queue, blocking read(), poll() and ioctl().
 *
 * Binds to this node (added by add-button-node.sh):
 *
 *   practice-button {
 *       compatible = "fabio,practice-button";
 *       button-gpios = <&gpio0 51 0>;     MIO51 = PB1, reads 1 when pressed
 *       debounce-interval = <20>;         ms, optional (default 20)
 *   };
 *
 * /dev/pbutton:
 *   read()   sleeps until a press, then returns struct pbutton_event records
 *            (whole records only). O_NONBLOCK and nothing queued: -EAGAIN.
 *   poll()   EPOLLIN when at least one event is queued.
 *   ioctl()  PBUTTON_IOC_GET_COUNT, _RESET, _SET_DEBOUNCE, _GET_DEBOUNCE
 *            (pbutton.h). Anything else: -ENOTTY.
 *
 * The interrupt has two halves:
 *   hard handler  interrupt context: takes the time, counts the edge,
 *                 wakes the thread. No sleeping.
 *   thread        a kernel thread: sleeps the debounce time, reads the
 *                 settled level, queues a press event, wakes readers.
 *
 * myled_irq owns line 51 at boot. Stop it first: /etc/init.d/S30myled stop
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/kfifo.h>
#include <linux/ktime.h>
#include <linux/miscdevice.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/property.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/wait.h>

#include "pbutton.h"

#define PBUTTON_FIFO_SIZE		16	/* events; kfifo needs a power of 2 */
#define PBUTTON_READ_MAX		8	/* events per read(): 8 x 16 bytes on the stack */
#define PBUTTON_DEBOUNCE_DEFAULT_MS	20

struct pbutton {
	struct device *dev;
	struct gpio_desc *button;
	int irq;
	struct miscdevice misc;		/* /dev/pbutton */
	wait_queue_head_t wq;		/* read() and poll() sleep here */

	/* lock protects the fields from here to the blank line. The hard
	 * handler takes it, so process context must take it with
	 * interrupts off (spin_lock_irq). */
	spinlock_t lock;
	DECLARE_KFIFO(events, struct pbutton_event, PBUTTON_FIFO_SIZE);
	u32 presses;
	u32 edges;
	u32 lost;
	u64 edge_ns;			/* time of the last edge, set by the hard handler */

	int stable;			/* last debounced level: used by the thread only */
	u32 debounce_ms;		/* one aligned word: READ_ONCE/WRITE_ONCE, no lock */
};

/* The misc core sets file->private_data to our struct miscdevice at open(). */
static inline struct pbutton *file_to_pbutton(struct file *file)
{
	return container_of(file->private_data, struct pbutton, misc);
}

/* ---------------- interrupt ---------------- */

/*
 * Hard handler ("top half"). Runs in interrupt context with interrupts
 * off on this CPU: no sleeping, no mutex, no msleep, keep it short.
 */
static irqreturn_t pbutton_hardirq(int irq, void *data)
{
	struct pbutton *pb = data;
	u64 now = ktime_get_ns();	/* first thing: the most accurate time */

	/* Interrupts are already off here: plain spin_lock is enough. */
	spin_lock(&pb->lock);
	pb->edges++;
	pb->edge_ns = now;
	spin_unlock(&pb->lock);

	return IRQ_WAKE_THREAD;		/* run pbutton_thread() next */
}

/*
 * Threaded handler ("bottom half"). A kernel thread (process context): it
 * may sleep. IRQF_ONESHOT keeps the line masked until it returns, so the
 * bounces during the msleep() do not start it again and again.
 */
static irqreturn_t pbutton_thread(int irq, void *data)
{
	struct pbutton *pb = data;
	struct pbutton_event ev = { };
	u32 debounce_ms = READ_ONCE(pb->debounce_ms);
	bool queued;
	int level;

	if (debounce_ms)
		msleep(debounce_ms);	/* let the contacts stop bouncing */

	level = gpiod_get_value_cansleep(pb->button);
	if (level < 0 || level == pb->stable)
		return IRQ_HANDLED;	/* read error, or a bounce: no real change */
	pb->stable = level;
	if (level == 0)
		return IRQ_HANDLED;	/* a release: not counted */

	/* Thread context, interrupts on: spin_lock_irq, or the hard handler
	 * could interrupt us on this CPU and spin on the lock forever. */
	spin_lock_irq(&pb->lock);
	pb->presses++;
	ev.timestamp_ns = pb->edge_ns;	/* the first edge, not now (+ debounce) */
	ev.count = pb->presses;
	queued = kfifo_put(&pb->events, ev);	/* 0 = queue full */
	if (!queued)
		pb->lost++;
	spin_unlock_irq(&pb->lock);

	wake_up_interruptible(&pb->wq);	/* readers and poll() */

	/* Log outside the lock: printing is slow. */
	if (queued)
		dev_info(pb->dev, "press %u\n", ev.count);
	else
		dev_warn(pb->dev, "event queue full, press %u lost\n", ev.count);
	return IRQ_HANDLED;
}

/* ---------------- /dev/pbutton ---------------- */

static int pbutton_open(struct inode *inode, struct file *file)
{
	/* A stream: no file position, no seeking. file->private_data is
	 * already set by the misc core. */
	return stream_open(inode, file);
}

static ssize_t pbutton_read(struct file *file, char __user *buf,
			    size_t count, loff_t *ppos)
{
	struct pbutton *pb = file_to_pbutton(file);
	struct pbutton_event ev[PBUTTON_READ_MAX];
	unsigned int max, n;
	size_t bytes;
	int ret;

	/* Whole events only: a buffer smaller than one event is a bug in
	 * the caller, not "try again". */
	if (count < sizeof(ev[0]))
		return -EINVAL;
	max = min_t(size_t, count / sizeof(ev[0]), ARRAY_SIZE(ev));

	for (;;) {
		/* Take events under the lock, into a kernel buffer. */
		spin_lock_irq(&pb->lock);
		n = kfifo_out(&pb->events, ev, max);
		spin_unlock_irq(&pb->lock);
		if (n > 0)
			break;

		if (file->f_flags & O_NONBLOCK)
			return -EAGAIN;

		/*
		 * Sleep (no CPU) until the condition is true. It is checked
		 * before sleeping and after every wake-up, so a press that
		 * comes between kfifo_out() above and here is not missed.
		 * A signal ends the wait with a non-zero return.
		 */
		ret = wait_event_interruptible(pb->wq,
				!kfifo_is_empty_spinlocked(&pb->events, &pb->lock));
		if (ret)
			return -ERESTARTSYS;
		/* Woken: loop and take again. Another reader may have been
		 * faster, then we sleep again. */
	}

	/* copy_to_user() may sleep (page fault): never under a spinlock. */
	bytes = n * sizeof(ev[0]);
	if (copy_to_user(buf, ev, bytes))
		return -EFAULT;
	return bytes;
}

static __poll_t pbutton_poll(struct file *file, poll_table *wait)
{
	struct pbutton *pb = file_to_pbutton(file);

	/* Does not sleep: it registers the wait queue, so a later
	 * wake_up_interruptible() makes poll() check again. */
	poll_wait(file, &pb->wq, wait);

	if (!kfifo_is_empty_spinlocked(&pb->events, &pb->lock))
		return EPOLLIN | EPOLLRDNORM;
	return 0;
}

static long pbutton_ioctl(struct file *file, unsigned int cmd,
			  unsigned long arg)
{
	struct pbutton *pb = file_to_pbutton(file);
	void __user *uarg = (void __user *)arg;
	struct pbutton_count c = { };
	u32 ms;

	switch (cmd) {
	case PBUTTON_IOC_GET_COUNT:
		/* Copy under the lock (a consistent snapshot), then copy to
		 * user space after unlocking. */
		spin_lock_irq(&pb->lock);
		c.presses = pb->presses;
		c.edges = pb->edges;
		c.lost = pb->lost;
		spin_unlock_irq(&pb->lock);
		if (copy_to_user(uarg, &c, sizeof(c)))
			return -EFAULT;
		return 0;

	case PBUTTON_IOC_RESET:
		spin_lock_irq(&pb->lock);
		pb->presses = 0;
		pb->edges = 0;
		pb->lost = 0;
		kfifo_reset(&pb->events);	/* drop queued events too */
		spin_unlock_irq(&pb->lock);
		dev_info(pb->dev, "reset\n");
		return 0;

	case PBUTTON_IOC_SET_DEBOUNCE:
		if (copy_from_user(&ms, uarg, sizeof(ms)))
			return -EFAULT;
		if (ms > PBUTTON_DEBOUNCE_MAX_MS)
			return -EINVAL;	/* a bad value, not a bad command */
		WRITE_ONCE(pb->debounce_ms, ms);
		dev_info(pb->dev, "debounce %u ms\n", ms);
		return 0;

	case PBUTTON_IOC_GET_DEBOUNCE:
		ms = READ_ONCE(pb->debounce_ms);
		if (copy_to_user(uarg, &ms, sizeof(ms)))
			return -EFAULT;
		return 0;

	default:
		/* "Not a typewriter": the standard answer to an unknown ioctl. */
		return -ENOTTY;
	}
}

static const struct file_operations pbutton_fops = {
	.owner = THIS_MODULE,
	.open = pbutton_open,
	.read = pbutton_read,
	.poll = pbutton_poll,
	.unlocked_ioctl = pbutton_ioctl,
	.compat_ioctl = compat_ptr_ioctl,	/* 32-bit programs on a 64-bit kernel */
};

/* ---------------- probe / remove ---------------- */

static int pbutton_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct pbutton *pb;
	u32 ms;
	int ret;

	pb = devm_kzalloc(dev, sizeof(*pb), GFP_KERNEL);
	if (!pb)
		return -ENOMEM;
	pb->dev = dev;
	spin_lock_init(&pb->lock);
	init_waitqueue_head(&pb->wq);
	INIT_KFIFO(pb->events);

	/* Optional property, same name as the gpio-keys binding. */
	if (device_property_read_u32(dev, "debounce-interval", &ms))
		ms = PBUTTON_DEBOUNCE_DEFAULT_MS;
	if (ms > PBUTTON_DEBOUNCE_MAX_MS)
		ms = PBUTTON_DEBOUNCE_MAX_MS;
	pb->debounce_ms = ms;

	/* "button" + "-gpios" = the button-gpios property of the node. */
	pb->button = devm_gpiod_get(dev, "button", GPIOD_IN);
	if (IS_ERR(pb->button))
		return dev_err_probe(dev, PTR_ERR(pb->button),
				     "cannot get button-gpios (-16 = busy: is myled_irq loaded?)\n");
	pb->stable = gpiod_get_value_cansleep(pb->button);
	if (pb->stable < 0)
		pb->stable = 0;

	pb->irq = gpiod_to_irq(pb->button);
	if (pb->irq < 0)
		return dev_err_probe(dev, pb->irq, "button has no interrupt\n");

	/* Everything the handlers use is ready: now the IRQ may fire. */
	ret = devm_request_threaded_irq(dev, pb->irq, pbutton_hardirq, pbutton_thread,
					IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
					"pbutton", pb);
	if (ret)
		return dev_err_probe(dev, ret, "cannot request IRQ %d\n", pb->irq);

	/* Last: after this, user space can open /dev/pbutton. */
	pb->misc.minor = MISC_DYNAMIC_MINOR;
	pb->misc.name = "pbutton";
	pb->misc.fops = &pbutton_fops;
	pb->misc.parent = dev;
	platform_set_drvdata(pdev, pb);
	ret = misc_register(&pb->misc);
	if (ret)
		return dev_err_probe(dev, ret, "misc_register failed\n");

	dev_info(dev, "/dev/pbutton ready: IRQ %d, debounce %u ms\n",
		 pb->irq, pb->debounce_ms);
	return 0;
}

static void pbutton_remove_common(struct platform_device *pdev)
{
	struct pbutton *pb = platform_get_drvdata(pdev);

	misc_deregister(&pb->misc);
	/* The IRQ and the GPIO are devm_: freed right after remove returns,
	 * the IRQ first (reverse order of probe), then pb. */
	dev_info(&pdev->dev, "removed after %u presses\n", pb->presses);
}

/* .remove returns void since kernel 6.11 (int before). The board runs 6.12. */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 11, 0)
static void pbutton_remove(struct platform_device *pdev)
{
	pbutton_remove_common(pdev);
}
#else
static int pbutton_remove(struct platform_device *pdev)
{
	pbutton_remove_common(pdev);
	return 0;
}
#endif

static const struct of_device_id pbutton_of_match[] = {
	{ .compatible = "fabio,practice-button" },
	{ }
};
MODULE_DEVICE_TABLE(of, pbutton_of_match);

static struct platform_driver pbutton_driver = {
	.probe = pbutton_probe,
	.remove = pbutton_remove,
	.driver = {
		.name = "pbutton",	/* not "practice-button": see exercise 05 */
		.of_match_table = pbutton_of_match,
	},
};
module_platform_driver(pbutton_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Practice: PB1 interrupt, event queue, read/poll/ioctl");
