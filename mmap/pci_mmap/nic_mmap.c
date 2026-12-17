#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/pci.h>
#include <linux/io.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/mm.h>
#include <linux/mutex.h>

#define NAME "nic"
#define BAR  0

static unsigned long base;
static int major;
static struct class *nic_class;
static DEFINE_MUTEX(nic_lock);

static const struct pci_device_id nic_ids[] = {
    { 0x17cb, 0x1103, PCI_ANY_ID, PCI_ANY_ID, 0, 0, 0 },
    { 0, }
};
MODULE_DEVICE_TABLE(pci, nic_ids);

static int nic_open(struct inode *inode, struct file *file)
{
    if (iminor(inode) != 0 || (file->f_mode & FMODE_WRITE))
        return -EINVAL;
    return 0;
}

static int nic_mmap(struct file *file, struct vm_area_struct *vma)
{
    unsigned long size = vma->vm_end - vma->vm_start;
    int ret;

    if (vma->vm_pgoff != 0 || size != PAGE_SIZE)
        return -EINVAL;

    mutex_lock(&nic_lock);
    if (!base)
        ret = -EINVAL;
    else
        ret = io_remap_pfn_range(vma, vma->vm_start,
                                 base >> PAGE_SHIFT, size,
                                 vma->vm_page_prot);
    mutex_unlock(&nic_lock);
    printk(KERN_INFO "nic_mmap: mmap size=%lu, result=%d\n", size, ret);
    return ret;
}

static const struct file_operations nic_fops = {
    .owner = THIS_MODULE,
    .open  = nic_open,
    .mmap  = nic_mmap,
};

static int nic_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
    unsigned long start = pci_resource_start(pdev, BAR);
    struct device *node;
    int ret;

    if (!(pci_resource_flags(pdev, BAR) & IORESOURCE_MEM) ||
        !start || (start & ~PAGE_MASK) ||
        pci_resource_len(pdev, BAR) < PAGE_SIZE)
        return -EINVAL;

    mutex_lock(&nic_lock);
    ret = -EBUSY;
    if (base || !request_mem_region(start, PAGE_SIZE, "nic_mmap"))
        goto out;

    ret = register_chrdev(0, NAME, &nic_fops);
    if (ret < 0)
        goto free_region;
    major = ret;

    nic_class = class_create("nic_mmap");
    if (IS_ERR(nic_class)) {
        ret = PTR_ERR(nic_class);
        goto free_chrdev;
    }

    node = device_create(nic_class, NULL, MKDEV(major, 0), NULL, NAME);
    if (IS_ERR(node)) {
        ret = PTR_ERR(node);
        goto free_class;
    }
    base = start;
    printk(KERN_INFO "nic_mmap: BAR0=0x%lx, /dev/nic major=%d minor=0\n",
           base, major);
    ret = 0;
    goto out;

free_class:
    class_destroy(nic_class);
free_chrdev:
    unregister_chrdev(major, NAME);
free_region:
    release_mem_region(start, PAGE_SIZE);
out:
    mutex_unlock(&nic_lock);
    return ret;
}

static void nic_remove(struct pci_dev *pdev)
{
    mutex_lock(&nic_lock);
    device_destroy(nic_class, MKDEV(major, 0));
    class_destroy(nic_class);
    unregister_chrdev(major, NAME);
    release_mem_region(base, PAGE_SIZE);
    base = 0;
    mutex_unlock(&nic_lock);
    printk(KERN_INFO "nic_mmap: removed\n");
}

static struct pci_driver nic_driver = {
    .name     = "nic_mmap",
    .id_table = nic_ids,
    .probe    = nic_probe,
    .remove   = nic_remove,
};

int init_module(void)
{
    return pci_register_driver(&nic_driver);
}

void cleanup_module(void)
{
    pci_unregister_driver(&nic_driver);
}

MODULE_LICENSE("GPL");
