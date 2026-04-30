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

/* ── ioctl handler ──────────────────────────────────────── */
static long led_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    int led_id;

    /* For LED_STATUS_ALL we don't need an id */
    if (cmd == LED_STATUS_ALL) {
        int mask = 0, i;
        for (i = 0; i < LED_COUNT; i++)
            if (led_state[i] == LED_STATE_ON) mask |= (1 << i);
        return copy_to_user((int __user *)arg, &mask, sizeof(mask)) ? -EFAULT : 0;
    }

    /* All other commands take a LED index */
    if (copy_from_user(&led_id, (int __user *)arg, sizeof(led_id)))
        return -EFAULT;
    if (led_id < 0 || led_id >= LED_COUNT)
        return -EINVAL;

    switch (cmd) {
    case LED_ON:
        led_state[led_id] = LED_STATE_ON;
        pr_info("led_ctrl: LED %d ON\n", led_id);
        break;
    case LED_OFF:
        led_state[led_id] = LED_STATE_OFF;
        pr_info("led_ctrl: LED %d OFF\n", led_id);
        break;
    case LED_BLINK:
        led_state[led_id] = LED_STATE_BLINK;
        pr_info("led_ctrl: LED %d BLINK\n", led_id);
        break;
    default:
        return -ENOTTY;
    }
    return 0;
}

static int led_open(struct inode *i, struct file *f)
{ 
    return 0; 
}

static int led_release(struct inode *i, struct file *f)
{ 
    return 0; 
}

static const struct file_operations led_fops = {
    .owner          = THIS_MODULE,
    .open           = led_open,
    .release        = led_release,
    .unlocked_ioctl = led_ioctl,
};

/* ── sysfs attributes ───────────────────────────────────── */
/* 
 * NEW CONCEPT: sysfs_show is called when userspace does: cat /sys/.../status
 * sysfs_store is called when userspace does: echo "1 on" > /sys/.../control
 */

static ssize_t status_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    int i, len = 0;
    const char *state_str[] = {"OFF", "ON", "BLINK"};

    for (i = 0; i < LED_COUNT; i++)
        len += scnprintf(buf + len, PAGE_SIZE - len,
                         "LED%d: %s\n", i, state_str[led_state[i]]);
    return len;
}

static ssize_t control_store(struct device *dev, struct device_attribute *attr,
                              const char *buf, size_t count)
{
    int led_id;
    char cmd[16];

    /* Expect: "0 on", "2 blink", "3 off" etc. */
    if (sscanf(buf, "%d %15s", &led_id, cmd) != 2)
        return -EINVAL;
    if (led_id < 0 || led_id >= LED_COUNT)
        return -EINVAL;

    if      (strcmp(cmd, "on")    == 0) led_state[led_id] = LED_STATE_ON;
    else if (strcmp(cmd, "off")   == 0) led_state[led_id] = LED_STATE_OFF;
    else if (strcmp(cmd, "blink") == 0) led_state[led_id] = LED_STATE_BLINK;
    else return -EINVAL;

    pr_info("led_ctrl: sysfs → LED %d = %s\n", led_id, cmd);
    return count;   /* IMPORTANT: always return count on success */
}

/* DEVICE_ATTR macro creates the sysfs attribute file */
static DEVICE_ATTR_RO(status);    /* read-only:  only show() */
static DEVICE_ATTR_WO(control);   /* write-only: only store() */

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