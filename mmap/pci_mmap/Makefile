obj-m += nic_mmap.o
KDIR ?= /lib/modules/$(shell uname -r)/build

.PHONY: all module app clean
all: app module

app: read_mac

read_mac: read_mac.c
	$(CC) -std=c11 -O2 -Wall -Wextra -o $@ $<

module:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	$(RM) read_mac
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
