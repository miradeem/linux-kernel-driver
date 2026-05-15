#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include "mydriver.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mir Adeem");
MODULE_DESCRIPTION("Phase 3: ioctl interface");

#define DEVICE_NAME "mydriver"
#define CLASS_NAME  "mydriver_class"
#define BUF_SIZE    256

static dev_t          dev_num;
static struct cdev    my_cdev;
static struct class  *my_class;
static struct device *my_device;
static char           kernel_buf[BUF_SIZE];
static int            buf_len = 0;
static int            device_mode = 0;

static int mydriver_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "mydriver: device opened\n");
    return 0;
}

static int mydriver_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "mydriver: device closed\n");
    return 0;
}

static ssize_t mydriver_read(struct file *file, char __user *ubuf,
                              size_t count, loff_t *ppos)
{
    int bytes_to_send = buf_len;
    if (*ppos > 0 || count < buf_len)
        return 0;
    if (copy_to_user(ubuf, kernel_buf, bytes_to_send))
        return -EFAULT;
    *ppos = bytes_to_send;
    printk(KERN_INFO "mydriver: sent %d bytes to user\n", bytes_to_send);
    return bytes_to_send;
}

static ssize_t mydriver_write(struct file *file, const char __user *ubuf,
                               size_t count, loff_t *ppos)
{
    int bytes_to_receive = min((size_t)(BUF_SIZE - 1), count);
    if (copy_from_user(kernel_buf, ubuf, bytes_to_receive))
        return -EFAULT;
    kernel_buf[bytes_to_receive] = '\0';
    buf_len = bytes_to_receive;
    printk(KERN_INFO "mydriver: received %d bytes from user\n", bytes_to_receive);
    return bytes_to_receive;
}

static long mydriver_ioctl(struct file *file, unsigned int cmd,
                            unsigned long arg)
{
    int mode;

    switch (cmd) {

    case MYDRIVER_CLEAR:
        memset(kernel_buf, 0, BUF_SIZE);
        buf_len = 0;
        printk(KERN_INFO "mydriver: buffer cleared\n");
        break;

    case MYDRIVER_GET_LEN:
        /* send buf_len back to user space */
        if (copy_to_user((int __user *)arg, &buf_len, sizeof(int)))
            return -EFAULT;
        printk(KERN_INFO "mydriver: reported buf_len=%d\n", buf_len);
        break;

    case MYDRIVER_SET_MODE:
        /* receive mode value from user space */
        if (copy_from_user(&mode, (int __user *)arg, sizeof(int)))
            return -EFAULT;
        device_mode = mode;
        printk(KERN_INFO "mydriver: mode set to %d\n", device_mode);
        break;

    default:
        return -ENOTTY; /* standard error for unknown ioctl command */
    }

    return 0;
}

static struct file_operations fops = {
    .owner          = THIS_MODULE,
    .open           = mydriver_open,
    .read           = mydriver_read,
    .write          = mydriver_write,
    .release        = mydriver_release,
    .unlocked_ioctl = mydriver_ioctl,
};

static int __init mydriver_init(void)
{
    if (alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME) < 0) {
        printk(KERN_ERR "mydriver: failed to allocate device number\n");
        return -1;
    }
    printk(KERN_INFO "mydriver: got major=%d minor=%d\n",
           MAJOR(dev_num), MINOR(dev_num));

    cdev_init(&my_cdev, &fops);
    if (cdev_add(&my_cdev, dev_num, 1) < 0) {
        unregister_chrdev_region(dev_num, 1);
        return -1;
    }

    my_class = class_create(THIS_MODULE, CLASS_NAME);
    if (IS_ERR(my_class)) {
        cdev_del(&my_cdev);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(my_class);
    }

    my_device = device_create(my_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(my_device)) {
        class_destroy(my_class);
        cdev_del(&my_cdev);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(my_device);
    }

    printk(KERN_INFO "mydriver: /dev/%s created\n", DEVICE_NAME);
    return 0;
}

static void __exit mydriver_exit(void)
{
    device_destroy(my_class, dev_num);
    class_destroy(my_class);
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "mydriver: unloaded\n");
}

module_init(mydriver_init);
module_exit(mydriver_exit);