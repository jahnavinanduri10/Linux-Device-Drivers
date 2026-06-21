#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>

#define PROC_NAME "proc_modify"
#define MAX_LEN 100

static char message[MAX_LEN];
static int logging_enabled;

static char message[MAX_LEN];
static int logging_enabled = 0;    // 0 = OFF, 1 = ON

ssize_t writer_read(struct file *file, char __user *buf,
                    size_t count, loff_t *ppos)
{
    char status[20];
    int len;

    if (logging_enabled)
        len = snprintf(status, sizeof(status), "Logging: ON\n");
    else
        len = snprintf(status, sizeof(status), "Logging: OFF\n");

    return simple_read_from_buffer(buf, count, ppos, status, len);
}

ssize_t writer_write(struct file *file, const char __user *buf,
                     size_t count, loff_t *ppos)
{
    if (count > MAX_LEN - 1)
        count = MAX_LEN - 1;

    if (copy_from_user(message, buf, count))
        return -EFAULT;

    message[count] = '\0';

    /* Remove newline if written using echo */
    message[strcspn(message, "\n")] = '\0';

    if (strncmp(message, "ON", 2) == 0)
        logging_enabled = 1;
    else if (strncmp(message, "OFF", 3) == 0)
        logging_enabled = 0;

    printk(KERN_INFO "Received from user: %s\n", message);
    printk(KERN_INFO "Logging %s\n",
           logging_enabled ? "ENABLED" : "DISABLED");

    return count;
}

static const struct proc_ops writer_fops = {
    .proc_read  = writer_read,
    .proc_write = writer_write,
};

static int __init proc_write_init(void)
{
    proc_create(PROC_NAME, 0666, NULL, &writer_fops);
    printk(KERN_INFO "/proc/%s created\n", PROC_NAME);
    return 0;
}

static void __exit proc_write_exit(void)
{
    remove_proc_entry(PROC_NAME, NULL);
    printk(KERN_INFO "/proc/%s removed\n", PROC_NAME);
}

module_init(proc_write_init);
module_exit(proc_write_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jahnavi");

