#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/jiffies.h>
#include <linux/moduleparam.h>
#include <linux/version.h>
#include <linux/uaccess.h>

#define USERNAME_SIZE 50

static dev_t dev;
static struct cdev my_cdev;
static struct class *my_class;

static unsigned long start_time;
static unsigned long time_limit_jiffies;

static int read_done = 0;
static int write_done = 0;
static char username[USERNAME_SIZE] = {0};

static int kernel_version[2];
static int time = 30; 

module_param_array(kernel_version, int, NULL, 0);
module_param(time, int, 0);
MODULE_PARM_DESC(kernel_version, "Expected kernel major and minor version");
MODULE_PARM_DESC(time, "Time limit in seconds");

static int my_open(struct inode *inode, struct file *file)
{
    return 0;
}

static ssize_t my_read(struct file *file, char __user *buf, size_t len, loff_t *off)
{
    const char msg[] = "Device read\n";

    if (*off > 0)
        return 0;

    if (copy_to_user(buf, msg, sizeof(msg)))
        return -EFAULT;

    *off += sizeof(msg);
    read_done = 1;
    printk(KERN_INFO "mydevice: Read done\n");

    return sizeof(msg);
}

static ssize_t my_write(struct file *file, const char __user *buf, size_t len, loff_t *off)
{
    size_t copy_len;

    printk(KERN_INFO "mydevice: Write called\n");

    if (!read_done) {
        printk(KERN_WARNING "mydevice: Write before read → FAIL\n");
        return -EINVAL;
    }

    if (time_after(jiffies, start_time + time_limit_jiffies)) {
        printk(KERN_WARNING "mydevice: Time exceeded\n");
        return -ETIME;
    }

    copy_len = min(len, (size_t)(USERNAME_SIZE - 1));
    if (copy_from_user(username, buf, copy_len)) {
        printk(KERN_ERR "mydevice: Error copying from user\n");
        return -EFAULT;
    }

    username[copy_len] = '\0';
    write_done = 1;
    printk(KERN_INFO "mydevice: Username: %s\n", username);

    return len;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = my_open,
    .read = my_read,
    .write = my_write,
};

static int __init my_init(void)
{
    int ret;

    printk(KERN_INFO "mydevice: Module loaded\n");

    start_time = jiffies;
    time_limit_jiffies = time * HZ;

    ret = alloc_chrdev_region(&dev, 0, 1, "mydevice");
    if (ret < 0) {
        printk(KERN_ERR "mydevice: Failed to allocate device number\n");
        return ret;
    }

    cdev_init(&my_cdev, &fops);
    ret = cdev_add(&my_cdev, dev, 1);
    if (ret < 0) {
        unregister_chrdev_region(dev, 1);
        printk(KERN_ERR "mydevice: Failed to add cdev\n");
        return ret;
    }

    my_class = class_create("my_class");
    if (IS_ERR(my_class)) {
        cdev_del(&my_cdev);
        unregister_chrdev_region(dev, 1);
        return PTR_ERR(my_class);
    }

    if (IS_ERR(device_create(my_class, NULL, dev, NULL, "mydevice"))) {
        class_destroy(my_class);
        cdev_del(&my_cdev);
        unregister_chrdev_region(dev, 1);
        return -EINVAL;
    }

    printk(KERN_INFO "mydevice: Major: %d Minor: %d\n", MAJOR(dev), MINOR(dev));

    if (kernel_version[0] != (LINUX_VERSION_CODE >> 16) ||
        kernel_version[1] != ((LINUX_VERSION_CODE >> 8) & 0xFF)) {
        printk(KERN_WARNING "mydevice: Kernel version mismatch\n");
        return -EINVAL;
    }

    return 0;
}

static void __exit my_exit(void)
{
    if (read_done && write_done &&
        time_before(jiffies, start_time + time_limit_jiffies)) {
        printk(KERN_INFO "mydevice: Successfully completed within time. User: %s\n", username);
    } else {
        printk(KERN_WARNING "mydevice: Failed to complete within time or order incorrect\n");
    }

    device_destroy(my_class, dev);
    class_destroy(my_class);
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev, 1);

    printk(KERN_INFO "mydevice: Module removed\n");
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Henna H Kabeer");
MODULE_DESCRIPTION("Character device module with read/write order and time limit");
