// SPDX-License-Identifier: GPL-2.0
/*
 * practice (model solution) - misc character device /dev/practice
 * holding a 64-byte buffer.
 *
 *   write(): stores the bytes at the file position; the stored data then
 *            ends where the write ended. A write that does not fit in
 *            the buffer is refused whole with -ENOSPC (nothing is stored).
 *   read():  returns stored bytes from the file position; 0 at the end
 *            (that is how cat and dd know the "file" is finished).
 *
 * One buffer for everybody: every open() sees the same data.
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
	loff_t pos = *ppos;
	size_t available;
	size_t to_copy;
	unsigned long not_copied;
	ssize_t ret;

	/* loff_t is signed. A negative position cannot come from read(),
	 * but checking it first makes the size_t arithmetic below safe. */
	if (pos < 0)
		return -EINVAL;

	/* Sleeps if another reader/writer holds the lock; a signal
	 * (Ctrl-C) while waiting makes the syscall return early. */
	if (mutex_lock_interruptible(&practice_lock))
		return -ERESTARTSYS;

	/* At or past the end of the data: 0 means "end of file". */
	if ((size_t)pos >= practice_len) {
		ret = 0;
		goto out_unlock;
	}

	/* pos < practice_len here, so this subtraction cannot wrap around. */
	available = practice_len - (size_t)pos;

	to_copy = count;
	if (to_copy > available)
		to_copy = available;

	/* copy_to_user returns the number of bytes it could NOT copy
	 * (0 = all good), not an error code. */
	not_copied = copy_to_user(ubuf, practice_buf + pos, to_copy);
	if (not_copied != 0) {
		ret = -EFAULT;
		goto out_unlock;
	}

	/* Move the file position, so the next read() continues after
	 * these bytes instead of returning them again. */
	*ppos = pos + to_copy;
	ret = to_copy;

out_unlock:
	mutex_unlock(&practice_lock);
	return ret;
}

static ssize_t practice_write(struct file *file, const char __user *ubuf,
			      size_t count, loff_t *ppos)
{
	loff_t pos = *ppos;
	size_t space;
	unsigned long not_copied;
	ssize_t ret;

	if (pos < 0)
		return -EINVAL;

	if (mutex_lock_interruptible(&practice_lock))
		return -ERESTARTSYS;

	/* Free room from pos to the end of the buffer. Check pos first:
	 * PRACTICE_BUF_SIZE - pos with pos > 64 would wrap around to a
	 * huge size_t and every write would "fit". */
	if (pos >= PRACTICE_BUF_SIZE) {
		space = 0;
	} else {
		space = PRACTICE_BUF_SIZE - (size_t)pos;
	}

	if (count > space) {
		pr_info("write of %zu bytes at %lld refused: %zu bytes free\n",
			count, pos, space);
		ret = -ENOSPC;
		goto out_unlock;
	}

	not_copied = copy_from_user(practice_buf + pos, ubuf, count);
	if (not_copied != 0) {
		ret = -EFAULT;
		goto out_unlock;
	}

	practice_len = pos + count;	/* the data now ends here */
	*ppos = pos + count;
	ret = count;			/* "I took all count bytes" */

	pr_info("wrote %zu bytes at %lld, %zu bytes stored\n",
		count, pos, practice_len);

out_unlock:
	mutex_unlock(&practice_lock);
	return ret;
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
MODULE_DESCRIPTION("Practice misc device with a 64-byte buffer");
