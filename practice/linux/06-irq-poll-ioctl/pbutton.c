// SPDX-License-Identifier: GPL-2.0
/*
 * pbutton (starter) - button PB1 as an event device: interrupt,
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
 * Goal, /dev/pbutton:
 *   read()   sleeps until a press, then returns struct pbutton_event records
 *            (whole records only). O_NONBLOCK and nothing queued: -EAGAIN.
 *   poll()   EPOLLIN when at least one event is queued.
 *   ioctl()  PBUTTON_IOC_GET_COUNT, _RESET, _SET_DEBOUNCE, _GET_DEBOUNCE
 *            (pbutton.h). Anything else: -ENOTTY.
 *
 * It compiles and loads as it is: probe works, the interrupt fires but
 * counts nothing, read() returns 0, every ioctl returns -ENOTTY.
 * Fill in TODO 1-5, then run test.sh on the board.
 * Compare when done: diff -u pbutton.c solution/pbutton.c
 *
 * myled_irq owns line 51 at boot. Stop it first: /etc/init.d/S30myled stop
 *
 * Stuck? Hints for each part: practice/visual/driver-irq.html, "Your turn".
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
	/*
	 * TODO 1: record the time of this edge and count it.
	 *         data is the struct pbutton. What do you do first, so that the
	 *         time is as exact as possible? Which spin_lock variant, with
	 *         interrupts already off? What happens if you return
	 *         IRQ_HANDLED instead of IRQ_WAKE_THREAD?
	 */
	return IRQ_WAKE_THREAD;		/* run pbutton_thread() next */
}

/*
 * Threaded handler ("bottom half"). A kernel thread (process context): it
 * may sleep. IRQF_ONESHOT keeps the line masked until it returns, so the
 * bounces during the msleep() do not start it again and again.
 */
static irqreturn_t pbutton_thread(int irq, void *data)
{
	/*
	 * TODO 2: wait until the contacts have settled, then decide: bounce,
	 *         release or press? For a press: count it, queue a struct
	 *         pbutton_event with the time of the EDGE (a full queue counts
	 *         as lost), wake the readers, and log it.
	 *         Which spin_lock variant here, and what must stay outside it?
	 */
	return IRQ_HANDLED;
}

/* ---------------- /dev/pbutton ---------------- */

/* (Given.) */
static int pbutton_open(struct inode *inode, struct file *file)
{
	/* A stream: no file position, no seeking. file->private_data is
	 * already set by the misc core. */
	return stream_open(inode, file);
}

static ssize_t pbutton_read(struct file *file, char __user *buf,
			    size_t count, loff_t *ppos)
{
	/*
	 * TODO 3: return 1 to PBUTTON_READ_MAX whole events, as many as fit in
	 *         count. Nothing queued: sleep until there is, or -EAGAIN with
	 *         O_NONBLOCK. No room for one event: -EINVAL. A signal:
	 *         -ERESTARTSYS. A bad pointer: -EFAULT.
	 *         copy_to_user() may sleep: where can it not be? After a
	 *         wake-up, can you be sure there is an event for you?
	 */
	return 0;
}

static __poll_t pbutton_poll(struct file *file, poll_table *wait)
{
	/*
	 * TODO 4: say whether an event is ready now, and which wait queue to
	 *         watch. This function never sleeps.
	 */
	return 0;
}

static long pbutton_ioctl(struct file *file, unsigned int cmd,
			  unsigned long arg)
{
	/*
	 * TODO 5: the four commands in pbutton.h. arg is a user-space pointer.
	 *         Bad pointer: -EFAULT. Debounce above PBUTTON_DEBOUNCE_MAX_MS:
	 *         -EINVAL. RESET also empties the queue.
	 *         Unknown command: -ENOTTY (already here).
	 */
	return -ENOTTY;
}

static const struct file_operations pbutton_fops = {
	.owner = THIS_MODULE,
	.open = pbutton_open,
	.read = pbutton_read,
	.poll = pbutton_poll,
	.unlocked_ioctl = pbutton_ioctl,
	.compat_ioctl = compat_ptr_ioctl,	/* 32-bit programs on a 64-bit kernel */
};

/* ---------------- probe / remove (given) ---------------- */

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
MODULE_DESCRIPTION("Practice: PB1 interrupt, event queue, read/poll/ioctl (starter)");
