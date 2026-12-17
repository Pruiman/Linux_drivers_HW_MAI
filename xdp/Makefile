# Makefile для Лабораторной работы №1: Интеграция page_pool и нативного XDP

obj-m += my_xdp_net.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

CLANG ?= clang
BPF_CFLAGS ?= -O2 -g -Wall -target bpf

# Определение архитектуры для заголовков libbpf / bpf_tracing.h
UNAME_M := $(shell uname -m)
ifeq ($(UNAME_M),x86_64)
	BPF_ARCH := x86
else ifeq ($(UNAME_M),aarch64)
	BPF_ARCH := arm64
else
	BPF_ARCH := $(UNAME_M)
endif

BPF_INCLUDES := -I/usr/include -I/usr/include/$(UNAME_M)-linux-gnu
BPF_DEFINES := -D__TARGET_ARCH_$(BPF_ARCH)

BPF_SRC := xdp_test_prog.c
BPF_OBJ := xdp_test_prog.o

.PHONY: all module bpf clean load unload xdp-attach xdp-detach test

all: module bpf

module:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

bpf: $(BPF_OBJ)

$(BPF_OBJ): $(BPF_SRC)
	$(CLANG) $(BPF_CFLAGS) $(BPF_DEFINES) $(BPF_INCLUDES) -c $< -o $@

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f $(BPF_OBJ)

load: module
	sudo insmod my_xdp_net.ko

unload:
	-sudo ip link set dev xdp1 xdp off 2>/dev/null || true
	sudo rmmod my_xdp_net

xdp-attach: bpf
	sudo ip link set dev xdp1 xdpdrv obj $(BPF_OBJ) sec xdp

xdp-detach:
	sudo ip link set dev xdp1 xdp off

test:
	@echo "=== Проверка режима XDP (ожидается 'driver') ==="
	sudo bpftool net show dev xdp1
	@echo "=== Проверка базовой связности (ICMP ping) ==="
	sudo ip netns exec ns_gen ping -c 3 -W 1 10.10.0.2
	@echo "=== Статистика драйвера (ethtool -S xdp1) ==="
	sudo ethtool -S xdp1 | grep xdp || true
