#include<linux/init.h>
#include<linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>

dev_t dev;
struct cdev my_cdev;
struct class *my_class;

static int my_open(struct inode *i,struct file *f) {
	return 0;
}
static ssize_t my_read (struct file *f,char __user *buf,size_t len,loff_t *off) {
	printk("Read called\n");
	return 0;
}
static ssize_t my_write (struct file *f,const char __user *buf,size_t len,loff_t *off) {
	printk("Write called\n");
	return len;
}

struct file_operations fops = {
	.owner = THIS_MODULE,
	.open = my_open,
	.read = my_read,
	.write = my_write,
};
	
static int __init my_init(void){
	printk("Module loaded\n");
	
	alloc_chrdev_region(&dev, 0, 1, "mydevice");

	cdev_init(&my_cdev,&fops);
	cdev_add(&my_cdev, dev, 1);

	my_class = class_create("my_class");
	device_create(my_class, NULL, dev, NULL, "mydevice");

	printk("Major: %d Minor: %d\n", MAJOR(dev), MINOR(dev));
	return 0;
}

static void __exit my_exit(void){
	device_destroy(my_class, dev);
	class_destroy(my_class);
	cdev_del(&my_cdev);
	unregister_chrdev_region(dev, 1);
	printk("Module removed\n");
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
