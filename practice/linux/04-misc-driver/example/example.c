// SPDX-License-Identifier: GPL-2.0
/*
 * Worked example for Linux exercise 04: /dev/visits counts its visitors.
 * practice/visual/char-driver.html runs this driver line by line
 * and explains it. Run it on the board. On the laptop:
 *     make push-example
 * On the board:
 *     insmod /root/ex04/example/example.ko
 *     cat /dev/visits
 *     rmmod example
 */
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

static int visits;
static DEFINE_MUTEX(visits_lock);

static ssize_t visits_read(
    struct file *file,
    char __user *ubuf,
    size_t count, loff_t *ppos)
{
    char text[24];
    int len;

    if (*ppos > 0)
        return 0;
    if (count < sizeof(text))
        return -EINVAL;

    if (mutex_lock_interruptible(
            &visits_lock))
        return -ERESTARTSYS;
    visits++;
    len = scnprintf(
        text, sizeof(text),
        "visit %d\n", visits);
    mutex_unlock(&visits_lock);

    if (copy_to_user(ubuf,
            text, len))
        return -EFAULT;
    *ppos = len;
    return len;
}

static const struct file_operations
visits_fops = {
    .owner = THIS_MODULE,
    .read = visits_read,
};

static struct miscdevice
visits_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "visits",
    .fops = &visits_fops,
};

static int __init visits_init(void)
{
    return misc_register(
        &visits_dev);
}

static void __exit visits_exit(void)
{
    misc_deregister(&visits_dev);
}

module_init(visits_init);
module_exit(visits_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Visitor count");
