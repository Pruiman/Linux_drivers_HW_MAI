#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/pci.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>

static const struct pci_device_id rtl8169_pci_tbl[] = {
	{ PCI_DEVICE(0x17cb, 0x1103)},
	{0,}
};

MODULE_DEVICE_TABLE (pci, rtl8169_pci_tbl);
MODULE_LICENSE("GPL");

struct net_device* demo_nic;

int demo_nic_open(struct net_device *dev) {
  netif_start_queue(dev);
  pr_info("demo_nic open, MAC %pM\n", dev->dev_addr);
  return 0;
}

int demo_nic_release(struct net_device *dev) {
  pr_info("demo_nic release\n");
  netif_stop_queue(dev);
  return 0;
}

netdev_tx_t demo_nic_xmit(struct sk_buff *skb, struct net_device *dev) {
  pr_info("demo_nic xmit: packet received, len = %u\n", skb->len);

  dev->stats.tx_bytes += skb->len;
  dev->stats.tx_packets++;

  dev_kfree_skb(skb);
  return NETDEV_TX_OK;
}

const struct net_device_ops demo_nic_netdev_ops = {
     .ndo_open = demo_nic_open,
     .ndo_stop = demo_nic_release,
     .ndo_start_xmit = demo_nic_xmit,
};

static ssize_t tx_packets_show(struct device *d, struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%lu\n", demo_nic->stats.tx_packets);
}

static ssize_t reset_store(struct device *d, struct device_attribute *attr, const char *buf, size_t count)
{
	demo_nic->stats.tx_packets = 0;
	demo_nic->stats.tx_bytes = 0;
	pr_info("demo_nic: counters reset\n");
	return count;
}

static DEVICE_ATTR_RO(tx_packets);
static DEVICE_ATTR_WO(reset);

static struct attribute *foo_attrs[] = {
	&dev_attr_tx_packets.attr,
	&dev_attr_reset.attr,
	NULL
};

static const struct attribute_group foo_group = {
	.attrs = foo_attrs
};

static int foo_probe(struct pci_dev *dev, const struct pci_device_id *ent) 
{
	printk(KERN_INFO "Load driver PCI probe \n");
	
	unsigned long  port_addr;
	int len;
	int i;
	 
	port_addr = pci_resource_start(dev,0);
	len       = pci_resource_len(dev,0);
	
	unsigned char* p = ioremap(port_addr, len);
	
	int j =0;
	unsigned char* ptr = p;
	for (i =0; i< len; i++) {
		if(ptr[i]==0x70) {
			printk(KERN_INFO"offset = %d",i);
			for(j=0;j<6;j++) {
			 	printk(KERN_INFO"MAC %x %x %x %x %x %x \n",(unsigned)ptr[i], (unsigned)ptr[i+1],(unsigned)ptr[i+2],(unsigned)ptr[i+3],(unsigned)ptr[i+4],(unsigned)ptr[i+5]);
			}
		}
		
	}

	for (j = 0; j < 6; j++) {
		printk(KERN_INFO"BAR%d phys addr = 0x%llx len = %llu \n", j, (unsigned long long)pci_resource_start(dev,j), (unsigned long long)pci_resource_len(dev,j));
	}

	for (i = 0; i < 100; i += 10) {
		printk(KERN_INFO"data[%d..%d]: %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x \n", i, i+9, ioread8(p+i), ioread8(p+i+1), ioread8(p+i+2), ioread8(p+i+3), ioread8(p+i+4), ioread8(p+i+5), ioread8(p+i+6), ioread8(p+i+7), ioread8(p+i+8), ioread8(p+i+9));
	}

	int result;
	unsigned char mac[6] = {0x38, 0xd5, 0x7a, 0xde, 0xe6, 0x77};

	demo_nic = alloc_etherdev(0);
	if (!demo_nic) {
		iounmap(p);
		return -ENOMEM;
	}
	demo_nic->netdev_ops = &demo_nic_netdev_ops;
	eth_hw_addr_set(demo_nic, mac);
	if ((result = register_netdev(demo_nic))) {
		pr_info("demo_nic: Error %d initalizing card ...", result);
		free_netdev(demo_nic);
		iounmap(p);
		return result;
	}
	pr_info("demo_nic registered, MAC %pM\n", demo_nic->dev_addr);

	if ((result = sysfs_create_group(&dev->dev.kobj, &foo_group))) {
		unregister_netdev(demo_nic);
		free_netdev(demo_nic);
		iounmap(p);
		return result;
	}

	pci_set_drvdata(dev, p);
	return 0;
}
static void foo_remove(struct pci_dev *dev)
{
//	unregister_chrdev(major,"MyPCI");
	sysfs_remove_group(&dev->dev.kobj, &foo_group);
	unregister_netdev(demo_nic);
	free_netdev(demo_nic);
	iounmap(pci_get_drvdata(dev));
	printk(KERN_INFO "Unload driver PCI remove \n");
}


static struct pci_driver rtl8169_pci_driver = {
	.name = "foo8169",
	.id_table = rtl8169_pci_tbl,
	.probe	  = foo_probe,
	.remove   = foo_remove
};


//module_pci_driver(rtl8169_pci_driver);


void cleanup_module(void)
{
	printk(KERN_INFO "Try Load driver PCI probe \n");
	pci_unregister_driver(&rtl8169_pci_driver);
}

int init_module (void) {
	printk(KERN_INFO "Try UnLoad driver PCI probe \n");
	return pci_register_driver(&rtl8169_pci_driver);
}