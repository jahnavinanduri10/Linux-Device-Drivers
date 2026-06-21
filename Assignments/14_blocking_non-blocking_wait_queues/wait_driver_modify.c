#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/string.h>

#define DEVICE_NAME "waitqdev"
#define CLASS_NAME  "waitclass"
#define BUF_LEN     256

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jahnavi");
MODULE_DESCRIPTION("Wait Queue Driver with Multi-Reader Support");

static dev_t dev_num;
static struct class *waitq_class;
static struct device *waitq_device;
static struct cdev waitq_cdev;

static char buffer[BUF_LEN];
static int data_available = 0;

/* New counters */
static int reader_count = 0;
static int resume_count = 0;

static DECLARE_WAIT_QUEUE_HEAD(wq);
static DEFINE_MUTEX(lock);

/*------------------------------------------------------*/

static int dev_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "[%s] opened\n", DEVICE_NAME);
    return 0;
}

static int dev_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "[%s] closed\n", DEVICE_NAME);
    return 0;
}

/*------------------------------------------------------*/

static ssize_t dev_read(struct file *file,
                        char __user *buf,
                        size_t len,
                        loff_t *off)
{
    int ret;

    if (file->f_flags & O_NONBLOCK) {

        if (!data_available)
            return -EAGAIN;

    } else {

        if (!data_available) {

            reader_count++;

            printk(KERN_INFO
                   "[%s] Reader blocked. Total blocked readers = %d\n",
                   DEVICE_NAME,
                   reader_count);
        }

        wait_event_interruptible(wq, data_available);

        resume_count++;

        printk(KERN_INFO
               "[%s] Reader resumed. Resume Count = %d\n",
               DEVICE_NAME,
               resume_count);

        printk(KERN_INFO
               "[%s] Blocked Readers = %d, Resumed Readers = %d\n",
               DEVICE_NAME,
               reader_count,
               resume_count);
    }

    mutex_lock(&lock);

    ret = simple_read_from_buffer(buf,
                                  len,
                                  off,
                                  buffer,
                                  strlen(buffer));

    data_available = 0;

    mutex_unlock(&lock);

    return ret;
}

/*------------------------------------------------------*/

static ssize_t dev_write(struct file *file,
                         const char __user *buf,
                         size_t len,
                         loff_t *off)
{
    if (len > BUF_LEN - 1)
        len = BUF_LEN - 1;

    mutex_lock(&lock);

    if (copy_from_user(buffer, buf, len)) {
        mutex_unlock(&lock);
        return -EFAULT;
    }

    buffer[len] = '\0';

    data_available = 1;

    mutex_unlock(&lock);

    wake_up_interruptible(&wq);

    printk(KERN_INFO
           "[%s] received: %s\n",
           DEVICE_NAME,
           buffer);

    return len;
}

/*------------------------------------------------------*/

static const struct file_operations fops = {

    .owner = THIS_MODULE,
    .open = dev_open,
    .release = dev_release,
    .read = dev_read,
    .write = dev_write,
};

/*------------------------------------------------------*/

static int __init waitq_init(void)
{
    int ret;

    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);

    if (ret)
        return ret;

    cdev_init(&waitq_cdev, &fops);

    ret = cdev_add(&waitq_cdev, dev_num, 1);

    if (ret) {
        unregister_chrdev_region(dev_num, 1);
        return ret;
    }

    waitq_class = class_create(CLASS_NAME);

    if (IS_ERR(waitq_class)) {
        cdev_del(&waitq_cdev);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(waitq_class);
    }

    waitq_device = device_create(waitq_class,
                                 NULL,
                                 dev_num,
                                 NULL,
                                 DEVICE_NAME);

    if (IS_ERR(waitq_device)) {
        class_destroy(waitq_class);
        cdev_del(&waitq_cdev);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(waitq_device);
    }

    printk(KERN_INFO
           "[%s] Driver Loaded\n",
           DEVICE_NAME);

    return 0;
}

/*------------------------------------------------------*/

static void __exit waitq_exit(void)
{
    device_destroy(waitq_class, dev_num);

    class_destroy(waitq_class);

    cdev_del(&waitq_cdev);

    unregister_chrdev_region(dev_num, 1);

    printk(KERN_INFO
           "[%s] unloaded\n",
           DEVICE_NAME);
}

module_init(waitq_init);
module_exit(waitq_exit);
