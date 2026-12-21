// SPDX-License-Identifier: GPL-2.0
/*
 * practice (starter) - misc character device /dev/practice
 * holding a 64-byte buffer.
 *
 * Goal:
 *   write(): store the bytes at the file position (*ppos); the stored data
 *            then ends where the write ended. A write that does not fit
 *            is refused whole with -ENOSPC (nothing stored).
 *   read():  return stored bytes from *ppos; return 0 at the end.
 *
 * It compiles and loads as it is: read returns 0 (empty), write returns
 * -EINVAL. Fill in the TODOs, then run test.sh on the board.
 * Compare when done: diff -u practice.c solution/practice.c
 *
 * Stuck? Hints for each function: practice/visual/char-driver.html, "Your turn".
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

#define PRACTICE_BUF_SIZE 64

static char practice_buf[PRACTICE_BUF_SIZE];
static size_t practice_len;		/* bytes of valid data in practice_buf */
static DEFINE_MUTEX(practice_lock);	/* protects practice_buf and practice_len */

static ssize_t practice_read(struct file *file, char __user *ubuf,
			     size_t count, loff_t *ppos)
{
	/*
	 * TODO: copy stored bytes from *ppos to user space, at most count,
	 *       and move *ppos. Return how many, or 0 at the end.
	 *       -ERESTARTSYS if a signal interrupts the wait for the lock,
	 *       -EFAULT for a bad user pointer. Unlock on EVERY way out.
	 *       Which check must come before practice_len - *ppos?
	 */
	return 0;
}

static ssize_t practice_write(struct file *file, const char __user *ubuf,
			      size_t count, loff_t *ppos)
{
	/*
	 * TODO: store count bytes at *ppos and move *ppos. The data now ends
	 *       where this write ended. Does not fit: store nothing, log a
	 *       message, return -ENOSPC. Other errors as in read.
	 *       Why does "echo hi > /dev/practice" hang if you return 0?
	 */
	return -EINVAL;
}

static const struct file_operations practice_fops = {
	.owner = THIS_MODULE,
	.read = practice_read,
	.write = practice_write,
};

/* A misc device is a character device with major 10 and a minor chosen
 * by the kernel. misc_register() also creates /dev/practice (devtmpfs). */
static struct miscdevice practice_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "practice",
	.fops = &practice_fops,
};

static int __init practice_init(void)
{
	int ret;

	ret = misc_register(&practice_misc);
	if (ret) {
		pr_err("misc_register failed: %d\n", ret);
		return ret;
	}

	pr_info("/dev/practice ready (major 10, minor %d), %d-byte buffer\n",
		practice_misc.minor, PRACTICE_BUF_SIZE);
	return 0;
}

static void __exit practice_exit(void)
{
	misc_deregister(&practice_misc);
	pr_info("removed\n");
}

module_init(practice_init);
module_exit(practice_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Practice misc device with a 64-byte buffer (starter)");
