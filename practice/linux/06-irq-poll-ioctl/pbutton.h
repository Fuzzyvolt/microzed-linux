/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * pbutton.h - what /dev/pbutton and user space agree on.
 *
 * Included by the driver (pbutton.c, solution/pbutton.c) and by the test
 * program (pbtest.c). A real driver keeps this in include/uapi/linux/.
 *
 * Only fixed-size types (__u32, __u64): the layout must be the same for
 * the 32-bit ARM board, the 64-bit laptop and the kernel.
 */
#ifndef PBUTTON_H
#define PBUTTON_H

#include <linux/ioctl.h>
#include <linux/types.h>

/* One press, as read() returns it. read() returns whole events only. */
struct pbutton_event {
	__u64 timestamp_ns;	/* CLOCK_MONOTONIC time of the first edge, ns */
	__u32 count;		/* press number since load or the last RESET */
	__u32 reserved;		/* 0; keeps the size at 16 on every CPU */
};

/* PBUTTON_IOC_GET_COUNT fills this in. */
struct pbutton_count {
	__u32 presses;		/* debounced presses */
	__u32 edges;		/* raw interrupts (press, release and bounce) */
	__u32 lost;		/* presses dropped because the event queue was full */
};

#define PBUTTON_DEBOUNCE_MAX_MS 1000

/*
 * ioctl numbers: _IO / _IOR / _IOW(type, nr, argument type).
 * The type ("magic") 0xB9 is not used in the kernel's list
 * (Documentation/userspace-api/ioctl/ioctl-number.rst, 6.12).
 * _IOR = the driver writes the argument (user space reads it),
 * _IOW = user space writes it (the driver reads it).
 */
#define PBUTTON_IOC_MAGIC 0xB9

#define PBUTTON_IOC_GET_COUNT    _IOR(PBUTTON_IOC_MAGIC, 1, struct pbutton_count)
#define PBUTTON_IOC_RESET        _IO(PBUTTON_IOC_MAGIC, 2)
#define PBUTTON_IOC_SET_DEBOUNCE _IOW(PBUTTON_IOC_MAGIC, 3, __u32)	/* ms */
#define PBUTTON_IOC_GET_DEBOUNCE _IOR(PBUTTON_IOC_MAGIC, 4, __u32)	/* ms */

#endif /* PBUTTON_H */
