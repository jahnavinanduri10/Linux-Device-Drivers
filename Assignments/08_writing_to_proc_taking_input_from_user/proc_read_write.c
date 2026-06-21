#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>

#define CONTROL_PROC "control"
#define STATUS_PROC  "status"
#define MAX_LEN      100

static char message[MAX_LEN];
static char state[20] = "Stopped";

/* Write to /proc/control */
static ssize_t control_write(struct file *file,
                             const char __user *buf,
                             size_t count,
                             loff_t *ppos)
{
    if (count > MAX_LEN - 1)
        count = MAX_LEN - 1;

    if (copy_from_user(message, buf, count))
        return -EFAULT;

    message[count] = '\0';

    /* Remove newline added by echo */
    message[strcspn(message, "\n")] = '\0';

    if (strcmp(message, "Start") == 0) {
        strcpy(state, "Running");
        printk(KERN_INFO "Command Received: Start\n");
    }
    else if (strcmp(message, "Stop") == 0) {
        strcpy(state, "Stopped");
        printk(KERN_INFO "Command Received: Stop\n");
    }
    else {
        printk(KERN_INFO "Unknown Command: %s\n", message);
    }

    return count;
}

/* Read from /proc/status */
static ssize_t status_read(struct file *file,
                           char __user *buf,
                           size_t count,
                           loff_t *ppos)
{
    char output[50];
    int len;

    len = snprintf(output, sizeof(output),
                   "Status: %s\n", state);

    return simple_read_from_buffer(buf,
                                   count,
                                   ppos,
                                   output,
                                   len);
}

/* Operations for /proc/control */
static const struct proc_ops control_fops = {
    .proc_write = control_write,
};

/* Operations for /proc/status */
static const struct proc_ops status_fops = {
    .proc_read = status_read,
};

/* Module Initialization */
static int __init proc_demo_init(void)
{
    if (!proc_create(CONTROL_PROC, 0666, NULL, &control_fops)) {
        printk(KERN_ERR "Failed to create /proc/control\n");
        return -ENOMEM;
    }

    if (!proc_create(STATUS_PROC, 0444, NULL, &status_fops)) {
        remove_proc_entry(CONTROL_PROC, NULL);
        printk(KERN_ERR "Failed to create /proc/status\n");
        return -ENOMEM;
    }

    printk(KERN_INFO "Created /proc/control and /proc/status\n");

    return 0;
}

/* Module Exit */
static void __exit proc_demo_exit(void)
{
    remove_proc_entry(CONTROL_PROC, NULL);
    remove_proc_entry(STATUS_PROC, NULL);

    printk(KERN_INFO "Removed /proc/control and /proc/status\n");
}

module_init(proc_demo_init);
module_exit(proc_demo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jahnavi");
MODULE_DESCRIPTION("Procfs Command-Response Interface Example");
