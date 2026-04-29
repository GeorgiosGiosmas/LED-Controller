#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/sysfs.h>
#include "led_ctrl.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("George Giosmas");
MODULE_DESCRIPTION("Virtual LED Controller with sysfs");

/* ── internal state ─────────────────────────────────────── */
static int led_state[LED_COUNT] = {0};   /* 0=off, 1=on, 2=blink */

static dev_t dev_num;
static struct cdev led_cdev;
static struct class *led_class;
static struct device *led_device;



static const struct file_operations led_fops = {
    .owner          = THIS_MODULE,
    .open           = led_open,
    .release        = led_release,
    .unlocked_ioctl = led_ioctl,
};

/* ── module init / exit ─────────────────────────────────── */
static int __init led_init(void)
{
    int ret;

    ret = alloc_chrdev_region(&dev_num, 0, 1, "led_ctrl");
    if (ret < 0) return ret;

    cdev_init(&led_cdev, &led_fops);
    ret = cdev_add(&led_cdev, dev_num, 1);
    if (ret < 0) goto err_region;

    led_class = class_create(THIS_MODULE, "led_ctrl");
    if (IS_ERR(led_class)) { 
        ret = PTR_ERR(led_class); 
        goto err_cdev; 
    }

    led_device = device_create(led_class, NULL, dev_num, NULL, "led_ctrl");
    if (IS_ERR(led_device)) { 
        ret = PTR_ERR(led_device); 
        goto err_class; 
    }

    /* Register sysfs files — they appear under the device's sysfs directory */
    ret = device_create_file(led_device, &dev_attr_status);
    if (ret) goto err_device;

    ret = device_create_file(led_device, &dev_attr_control);
    if (ret) goto err_status_attr;

    pr_info("led_ctrl: loaded. Major=%d\n", MAJOR(dev_num));
    return 0;

err_status_attr:
    device_remove_file(led_device, &dev_attr_status);
err_device:
    device_destroy(led_class, dev_num);
err_class:
    class_destroy(led_class);
err_cdev:
    cdev_del(&led_cdev);
err_region:
    unregister_chrdev_region(dev_num, 1);
    return ret;
}

static void __exit led_exit(void)
{
    device_remove_file(led_device, &dev_attr_control);
    device_remove_file(led_device, &dev_attr_status);
    device_destroy(led_class, dev_num);
    class_destroy(led_class);
    cdev_del(&led_cdev);
    unregister_chrdev_region(dev_num, 1);
    pr_info("led_ctrl: unloaded\n");
}

module_init(led_init);
module_exit(led_exit);