// SPDX-License-Identifier: GPL-2.0
/*
 * dtpractice (model solution) - a platform driver bound by the device tree.
 *
 * Matches this node (added by add-practice-node.sh):
 *
 *   practice {
 *       compatible = "fabio,practice";
 *       practice,greeting = "Hello from the device tree";   (required)
 *       practice,repeat = <3>;                               (optional, default 1)
 *   };
 *
 * probe() reads the two properties, logs the greeting "repeat" times
 * (at most 5), and shows both values in sysfs:
 *   /sys/bus/platform/devices/practice/greeting
 *   /sys/bus/platform/devices/practice/repeat
 *
 * The driver is called "dtpractice", NOT "practice": the platform bus
 * also matches a device to a driver with the same name, which would
 * hide the compatible-string experiments (README, "Common mistakes").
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

/* ---------------- sysfs: read-only attributes ---------------- */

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
	u32 lines_to_print;
	u32 i;
	int ret;

	dev_info(dev, "probe\n");

	/* devm_: freed automatically when the device is unbound. */
	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	/* Required property: refuse to bind without it. */
	ret = device_property_read_string(dev, "practice,greeting", &priv->greeting);
	if (ret)
		return dev_err_probe(dev, ret, "missing practice,greeting\n");

	/* Optional property: use a default when it is missing. */
	ret = device_property_read_u32(dev, "practice,repeat", &priv->repeat);
	if (ret) {
		dev_info(dev, "no practice,repeat, using 1\n");
		priv->repeat = 1;
	}

	lines_to_print = priv->repeat;
	if (lines_to_print > MAX_REPEAT)
		lines_to_print = MAX_REPEAT;

	for (i = 0; i < lines_to_print; i++)
		dev_info(dev, "%u: %s\n", i + 1, priv->greeting);

	/* The sysfs show functions find priv through the device. Set it
	 * before probe returns: the attributes appear right after. */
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
	{ .compatible = "fabio,practice" },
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
MODULE_DESCRIPTION("Practice platform driver matched by the device tree");
