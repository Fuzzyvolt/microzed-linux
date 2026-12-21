// SPDX-License-Identifier: GPL-2.0
/*
 * The complete program of the lesson "Device tree and drivers"
 * (practice/visual/device-tree.html): a driver for a pretend fan.
 *
 * It needs this node in the device tree (README, "The page's example"):
 *
 *   fan {
 *       compatible = "kit,fan";
 *       max-rpm = <3000>;
 *   };
 *
 * Laptop, in the folder above this one:   make push-example
 * Board:   insmod /root/ex05/example/example.ko; dmesg | tail -n 3
 *
 * There is no real fan: the driver only calculates and logs.
 * Lines are short and indented with 4 spaces, so they fit on a phone.
 */
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/property.h>

struct fan {
    u32 max_rpm;
    u32 pulses;
};

static int fan_probe(
    struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;
    struct fan *fan;
    int ret;

    fan = devm_kzalloc(dev,
        sizeof(*fan), GFP_KERNEL);
    if (!fan)
        return -ENOMEM;

    ret = device_property_read_u32(
        dev, "max-rpm",
        &fan->max_rpm);
    if (ret)
        return dev_err_probe(dev,
            ret, "no max-rpm\n");

    ret = device_property_read_u32(
        dev,
        "pulses-per-revolution",
        &fan->pulses);
    if (ret)
        fan->pulses = 2;

    platform_set_drvdata(pdev, fan);
    dev_info(dev,
        "%u rpm, %u pulses\n",
        fan->max_rpm, fan->pulses);
    return 0;
}

static void fan_remove(
    struct platform_device *pdev)
{
    struct fan *fan =
        platform_get_drvdata(pdev);

    dev_info(&pdev->dev,
        "bye, %u rpm\n",
        fan->max_rpm);
}

static const struct of_device_id
fan_match[] = {
    { .compatible = "kit,fan" },
    { }
};
MODULE_DEVICE_TABLE(of, fan_match);

static struct platform_driver
drv = {
    .probe = fan_probe,
    .remove = fan_remove,
    .driver = {
        .name = "kitfan",
        .of_match_table = fan_match,
    },
};
module_platform_driver(drv);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Example fan");
