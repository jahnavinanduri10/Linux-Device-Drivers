#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>

#define DEVICE_NAME "mychardev"
#define BUFFER_SIZE 1024

static int major;
static char device_buffer[BUFFER_SIZE];
static int open_count = 0;
static int last_bytes_written = 0;

/* Open */
static int dev_open(struct inode *inode, struct file *file)
{
    open_count++;
    printk(KERN_INFO "[%s] Device opened %d times\n",
           DEVICE_NAME, open_count);

    return 0;
}

/* Read */
static ssize_t dev_read(struct file *file,
                        char __user *buf,
                        size_t len,
                        loff_t *offset)
{
    char message[64];
    int msg_len;

    msg_len = snprintf(message,
                       sizeof(message),
                       "You wrote %d bytes last time.\n",
                       last_bytes_written);

    return simple_read_from_buffer(buf,
                                   len,
                                   offset,
                                   message,
                                   msg_len);
}

/* Write */
static ssize_t dev_write(struct file *file,
                         const char __user *buf,
                         size_t len,
                         loff_t *offset)
{
    if (len > BUFFER_SIZE - 1)
        len = BUFFER_SIZE - 1;

    if (copy_from_user(device_buffer, buf, len))
        return -EFAULT;

    device_buffer[len] = '\0';

    last_bytes_written = len;

    printk(KERN_INFO "[%s] Received: %s\n",
           DEVICE_NAME, device_buffer);

    return len;
}

/* Close */
static int dev_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "[%s] Device closed\n", DEVICE_NAME);
    return 0;
}

/* File operations */
static struct file_operations fops = {
    .owner   = THIS_MODULE,
    .open    = dev_open,
    .read    = dev_read,
    .write   = dev_write,
    .release = dev_release,
};

/* Module Initialization */
static int __init char_driver_init(void)
{
    major = register_chrdev(0, DEVICE_NAME, &fops);

    if (major < 0) {
        printk(KERN_ALERT "[%s] Failed to register character device\n",
               DEVICE_NAME);
        return major;
    }

    printk(KERN_INFO "[%s] Registered with major number %d\n",
           DEVICE_NAME, major);

    return 0;
}

/* Module Exit */
static void __exit char_driver_exit(void)
{
    unregister_chrdev(major, DEVICE_NAME);

    printk(KERN_INFO "[%s] Character driver unregistered\n",
           DEVICE_NAME);
}

module_init(char_driver_init);
module_exit(char_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jahnavi");
MODULE_DESCRIPTION("Character Driver - Track Last Bytes Written");
