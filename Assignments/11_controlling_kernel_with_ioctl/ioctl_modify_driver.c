#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/ioctl.h>
#include <linux/string.h>

#define DEVICE_NAME "ioctl_driver"

#define IOCTL_MAGIC 'k'

#define IOCTL_GET_COUNT    _IOR(IOCTL_MAGIC, 1, int)
#define IOCTL_RESET_BUFFER _IO(IOCTL_MAGIC, 2)
#define IOCTL_SET_DEBUG    _IOW(IOCTL_MAGIC, 3, int)

#define BUFFER_SIZE 256

static char buffer[BUFFER_SIZE];
static int write_count = 0;
static int debug_mode = 0;
static int major;

static DEFINE_MUTEX(buffer_lock);

/* Open */
static int dev_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "[%s] Device opened\n", DEVICE_NAME);
    return 0;
}

/* Close */
static int dev_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "[%s] Device closed\n", DEVICE_NAME);
    return 0;
}

/* Write */
static ssize_t dev_write(struct file *file,
                         const char __user *buf,
                         size_t len,
                         loff_t *off)
{
    if (len > BUFFER_SIZE - 1)
        len = BUFFER_SIZE - 1;

    mutex_lock(&buffer_lock);

    if (copy_from_user(buffer, buf, len)) {
        mutex_unlock(&buffer_lock);
        return -EFAULT;
    }

    buffer[len] = '\0';
    write_count++;

    printk(KERN_INFO "[%s] Received: %s\n",
           DEVICE_NAME, buffer);

    if (debug_mode) {

        printk(KERN_INFO "========== DEBUG ==========\n");
        printk(KERN_INFO "Buffer      : %s\n", buffer);
        printk(KERN_INFO "Bytes       : %zu\n", len);
        printk(KERN_INFO "Write Count : %d\n", write_count);
        printk(KERN_INFO "===========================\n");
    }

    mutex_unlock(&buffer_lock);

    return len;
}

/* Read */
static ssize_t dev_read(struct file *file,
                        char __user *buf,
                        size_t len,
                        loff_t *off)
{
    return simple_read_from_buffer(buf,
                                   len,
                                   off,
                                   buffer,
                                   strlen(buffer));
}

/* IOCTL */
static long dev_ioctl(struct file *file,
                      unsigned int cmd,
                      unsigned long arg)
{
    int value;

    switch (cmd) {

    case IOCTL_GET_COUNT:

        if (copy_to_user((int __user *)arg,
                         &write_count,
                         sizeof(write_count)))
            return -EFAULT;

        printk(KERN_INFO "[%s] Sent write_count = %d\n",
               DEVICE_NAME,
               write_count);

        break;

    case IOCTL_RESET_BUFFER:

        mutex_lock(&buffer_lock);

        memset(buffer, 0, BUFFER_SIZE);
        write_count = 0;

        mutex_unlock(&buffer_lock);

        printk(KERN_INFO "[%s] Buffer reset\n",
               DEVICE_NAME);

        break;

    case IOCTL_SET_DEBUG:

        if (copy_from_user(&value,
                           (int __user *)arg,
                           sizeof(value)))
            return -EFAULT;

        debug_mode = value ? 1 : 0;

        printk(KERN_INFO "[%s] Debug mode %s\n",
               DEVICE_NAME,
               debug_mode ? "ENABLED" : "DISABLED");

        break;

    default:
        return -EINVAL;
    }

    return 0;
}

/* File operations */
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = dev_open,
    .read = dev_read,
    .write = dev_write,
    .unlocked_ioctl = dev_ioctl,
    .release = dev_release,
};

/* Init */
static int __init ioctl_driver_init(void)
{
    major = register_chrdev(0, DEVICE_NAME, &fops);

    if (major < 0) {
        printk(KERN_ERR "Failed to register device\n");
        return major;
    }

    printk(KERN_INFO "[%s] Registered with major number %d\n",
           DEVICE_NAME,
           major);

    return 0;
}

/* Exit */
static void __exit ioctl_driver_exit(void)
{
    unregister_chrdev(major, DEVICE_NAME);

    printk(KERN_INFO "[%s] Driver unloaded\n",
           DEVICE_NAME);
}

module_init(ioctl_driver_init);
module_exit(ioctl_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jahnavi");
MODULE_DESCRIPTION("Character Driver with IOCTL Debug Mode");
