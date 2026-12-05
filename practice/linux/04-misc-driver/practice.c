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
	 * TODO 1: take practice_lock with mutex_lock_interruptible()
	 *         (return -ERESTARTSYS if it fails). Unlock on EVERY way out.
	 * TODO 2: if *ppos is at or past practice_len, return 0 (end of file).
	 * TODO 3: bytes to copy = the smaller of count and (practice_len - *ppos).
	 *         Do the subtraction only after the check in TODO 2. Why?
	 * TODO 4: copy_to_user(ubuf, practice_buf + *ppos, n).
	 *         It returns the number of bytes NOT copied: not 0 -> -EFAULT.
	 * TODO 5: advance *ppos by n, return n.
	 */
	return 0;
}

static ssize_t practice_write(struct file *file, const char __user *ubuf,
			      size_t count, loff_t *ppos)
{
	/*
	 * TODO 1: take the lock (as in read).
	 * TODO 2: free space = PRACTICE_BUF_SIZE - *ppos (careful if *ppos
	 *         is already >= PRACTICE_BUF_SIZE). If count > space:
	 *         pr_info() a message and return -ENOSPC.
	 * TODO 3: copy_from_user(practice_buf + *ppos, ubuf, count);
	 *         not 0 -> -EFAULT.
	 * TODO 4: practice_len = *ppos + count; advance *ppos; return count.
	 *         Not 0: why does "echo hi > /dev/practice" hang if write
	 *         returns 0?
	 * Never call write() or vfs_write() from in here.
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
