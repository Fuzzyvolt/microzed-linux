// SPDX-License-Identifier: GPL-2.0
/*
 * dtpractice (starter) - a platform driver bound by the device tree.
 *
 * Goal: bind to this node (added by add-practice-node.sh):
 *
 *   practice {
 *       compatible = "fabio,practice";
 *       practice,greeting = "Hello from the device tree";   (required)
 *       practice,repeat = <3>;                               (optional, default 1)
 *   };
 *
 * probe() reads the two properties, logs the greeting "repeat" times
 * (at most 5), and the sysfs files greeting and repeat show them.
 *
 * It compiles and loads as it is, but binds to nothing until you fix the
 * match table (TODO 1). Compare when done:
 *     diff -u dtpractice.c solution/dtpractice.c
 *
 * Stuck? Hints for each TODO: practice/visual/device-tree.html, "Your turn".
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/device.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/property.h>
#include <linux/slab.h>
#include <linux/sysfs.h>
#include <linux/version.h>

#define MAX_REPEAT 5

/* One per bound device, allocated in probe. */
struct dtpractice {
	const char *greeting;	/* points into the device tree, no copy needed */
	u32 repeat;
};

/* ---------------- sysfs: read-only attributes (given) ---------------- */

static ssize_t greeting_show(struct device *dev, struct device_attribute *attr,
			     char *buf)
{
	struct dtpractice *priv = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%s\n", priv->greeting);
}
static DEVICE_ATTR_RO(greeting);	/* defines dev_attr_greeting, mode 0444 */

static ssize_t repeat_show(struct device *dev, struct device_attribute *attr,
			   char *buf)
{
	struct dtpractice *priv = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%u\n", priv->repeat);
}
static DEVICE_ATTR_RO(repeat);

static struct attribute *dtpractice_attrs[] = {
	&dev_attr_greeting.attr,
	&dev_attr_repeat.attr,
	NULL,
};
ATTRIBUTE_GROUPS(dtpractice);		/* defines dtpractice_groups */

/* ---------------- probe / remove ---------------- */

static int dtpractice_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct dtpractice *priv;

	dev_info(dev, "probe\n");

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	/* Placeholders, so the sysfs files work before you finish. */
	priv->greeting = "TODO";
	priv->repeat = 0;

	/*
	 * TODO 2: read "practice,greeting". It is required: without it,
	 *         log why and refuse to bind.
	 * TODO 3: read "practice,repeat". It is optional: default 1, and
	 *         log that you used the default.
	 * TODO 4: log the greeting "repeat" times, at most MAX_REPEAT.
	 * <linux/property.h> has the functions that read properties.
	 */

	/* The sysfs show functions find priv through the device. */
	platform_set_drvdata(pdev, priv);
	return 0;
}

/* .remove returns void since kernel 6.11 (int before). The board runs 6.12. */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 11, 0)
static void dtpractice_remove(struct platform_device *pdev)
{
	dev_info(&pdev->dev, "remove\n");
}
#else
static int dtpractice_remove(struct platform_device *pdev)
{
	dev_info(&pdev->dev, "remove\n");
	return 0;
}
#endif

/* ---------------- matching ---------------- */

static const struct of_device_id dtpractice_of_match[] = {
	/* TODO 1: the compatible string of the node (see the top of the file). */
	{ .compatible = "todo,fill-me-in" },
	{ }	/* end of table */
};
MODULE_DEVICE_TABLE(of, dtpractice_of_match);

static struct platform_driver dtpractice_driver = {
	.probe = dtpractice_probe,
	.remove = dtpractice_remove,
	.driver = {
		.name = "dtpractice",
		.of_match_table = dtpractice_of_match,
		.dev_groups = dtpractice_groups,	/* sysfs files, added after probe */
	},
};
module_platform_driver(dtpractice_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Practice platform driver matched by the device tree (starter)");
