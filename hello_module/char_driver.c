#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/ioctl.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/mutex.h>
#include <linux/kthread.h>
#include <linux/sched/task.h>
#include <linux/delay.h>

#define MAGIC_NUM 0xF1
#define IOC_CLEAR _IO(MAGIC_NUM, 0)

#define DEVS 3
#define BUF_N 5
#define MAX_NUM 99
#define PERIOD_MS 500

struct my_dev {
    int buf[BUF_N];
    int ir, iw, count;
    int dead;
    struct mutex lock;
    wait_queue_head_t wq;
    struct task_struct *ts;
};

static dev_t dev;
static struct cdev my_cdev;
static struct class *dev_class;
static struct my_dev devs[DEVS];

static int thread_fn(void *data)
{
    struct my_dev *d = data;
    int n = d - devs;

    while (!kthread_should_stop()) {
        msleep(PERIOD_MS);

        mutex_lock(&d->lock);
        if (d->count == BUF_N) {
            d->dead = 1;
            mutex_unlock(&d->lock);
            wake_up_interruptible(&d->wq);
            return 0;
        }
        d->buf[d->iw] = n;
        d->iw = (d->iw + 1) % BUF_N;
        d->count++;
        mutex_unlock(&d->lock);

        wake_up_interruptible(&d->wq);
        n = (n + 1) % (MAX_NUM + 1);
    }
    return 0;
}

static int device_open(struct inode *inode, struct file *filp)
{
    struct my_dev *d = &devs[iminor(inode)];
    struct task_struct *ts;

    if (d->ts)
        return -EBUSY;

    d->ir = 0;
    d->iw = 0;
    d->count = 0;
    d->dead = 0;

    ts = kthread_create(thread_fn, d, "ext_thread%d", iminor(inode));
    if (IS_ERR(ts))
        return PTR_ERR(ts);

    get_task_struct(ts);
    d->ts = ts;
    filp->private_data = d;
    wake_up_process(ts);
    return 0;
}

static int device_release(struct inode *inode, struct file *filp)
{
    struct my_dev *d = filp->private_data;

    kthread_stop(d->ts);
    put_task_struct(d->ts);
    d->ts = NULL;
    return 0;
}

static ssize_t device_read(struct file *filp, char __user *buffer, size_t len, loff_t *offs)
{
    struct my_dev *d = filp->private_data;
    size_t i;

    if (len < sizeof(int))
        return -EINVAL;

    if (d->count == 0) {
        if (d->dead)
            return 0;
        if (filp->f_flags & O_NONBLOCK)
            return -EAGAIN;
        if (wait_event_interruptible(d->wq, d->count > 0 || d->dead))
            return -ERESTARTSYS;
    }

    mutex_lock(&d->lock);
    for (i = 0; i < len / sizeof(int) && d->count > 0; i++) {
        if (put_user(d->buf[d->ir], (int __user *)buffer + i)) {
            mutex_unlock(&d->lock);
            return -EFAULT;
        }
        d->ir = (d->ir + 1) % BUF_N;
        d->count--;
    }
    mutex_unlock(&d->lock);

    return i * sizeof(int);
}

static long device_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
    struct my_dev *d = filp->private_data;

    switch (cmd) {
    case IOC_CLEAR:
        mutex_lock(&d->lock);
        d->ir = 0;
        d->iw = 0;
        d->count = 0;
        mutex_unlock(&d->lock);
        break;
    default:
        return -ENOTTY;
    }
    return 0;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = device_read,
    .open = device_open,
    .release = device_release,
    .unlocked_ioctl = device_ioctl,
};

static int __init my_init(void)
{
    int i;

    for (i = 0; i < DEVS; i++) {
        mutex_init(&devs[i].lock);
        init_waitqueue_head(&devs[i].wq);
    }

    if (alloc_chrdev_region(&dev, 0, DEVS, "ext_Dev") < 0)
        return -1;

    cdev_init(&my_cdev, &fops);
    my_cdev.owner = THIS_MODULE;
    if (cdev_add(&my_cdev, dev, DEVS) < 0)
        goto r_region;

    dev_class = class_create("etx_class");
    if (IS_ERR(dev_class))
        goto r_cdev;

    for (i = 0; i < DEVS; i++) {
        if (IS_ERR(device_create(dev_class, NULL, MKDEV(MAJOR(dev), i), NULL, "ext_device%d", i)))
            goto r_device;
    }
    return 0;

r_device:
    while (--i >= 0)
        device_destroy(dev_class, MKDEV(MAJOR(dev), i));
    class_destroy(dev_class);
r_cdev:
    cdev_del(&my_cdev);
r_region:
    unregister_chrdev_region(dev, DEVS);
    return -1;
}

static void __exit my_exit(void)
{
    int i;

    for (i = 0; i < DEVS; i++)
        device_destroy(dev_class, MKDEV(MAJOR(dev), i));
    class_destroy(dev_class);
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev, DEVS);
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");