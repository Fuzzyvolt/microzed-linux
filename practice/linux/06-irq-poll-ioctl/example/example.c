// SPDX-License-Identifier: GPL-2.0
/*
 * The example of the lesson page (practice/visual/driver-irq.html):
 * a dripping tap, /dev/drip. read() sleeps until a drop has fallen.
 *
 * It needs no hardware and no device tree node: a kernel timer plays
 * the tap, and its interrupt comes once a second.
 *
 * On the laptop, in the exercise's folder:  make push-example
 * On the board:   insmod /root/ex06/example/example.ko
 *                 cat /dev/drip          (stop it with Ctrl-C)
 *                 rmmod example
 */
#include <linux/fs.h>
#include <linux/hrtimer.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/uaccess.h>

static DEFINE_SPINLOCK(lock);
static DECLARE_WAIT_QUEUE_HEAD(wq);
static struct hrtimer tap;
static int drops;

static enum hrtimer_restart
drip(struct hrtimer *timer)
{
    spin_lock(&lock);
    drops++;
    spin_unlock(&lock);

    wake_up_interruptible(&wq);
    hrtimer_forward_now(timer,
        ms_to_ktime(1000));
    return HRTIMER_RESTART;
}

static ssize_t drip_read(
    struct file *file,
    char __user *buf,
    size_t size, loff_t *pos)
{
    char msg[16];
    int n, len;

    if (size < sizeof(msg))
        return -EINVAL;
    if (wait_event_interruptible(wq,
            READ_ONCE(drops) > 0))
        return -ERESTARTSYS;

    spin_lock_irq(&lock);
    n = drops;
    drops = 0;
    spin_unlock_irq(&lock);

    len = scnprintf(msg,
        sizeof(msg), "%d\n", n);
    if (copy_to_user(buf, msg, len))
        return -EFAULT;
    return len;
}

static const struct file_operations
drip_fops = {
    .owner = THIS_MODULE,
    .read = drip_read,
};

static struct miscdevice dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "drip",
    .fops = &drip_fops,
};

static int __init drip_init(void)
{
    int ret = misc_register(&dev);

    if (ret)
        return ret;
    hrtimer_init(&tap,
        CLOCK_MONOTONIC,
        HRTIMER_MODE_REL);
    tap.function = drip;
    hrtimer_start(&tap,
        ms_to_ktime(1000),
        HRTIMER_MODE_REL);
    return 0;
}

static void __exit drip_exit(void)
{
    misc_deregister(&dev);
    hrtimer_cancel(&tap);
}

module_init(drip_init);
module_exit(drip_exit);
MODULE_DESCRIPTION("dripping tap");
MODULE_LICENSE("GPL");
