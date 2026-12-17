# Linux_drivers_HW_MAI

Миронов Артём Игоревич, М3О-412Б-23

sudo rmmod ath11k_pci
echo 1 | sudo tee /sys/bus/pci/devices/0000:01:00.0/enable
sudo insmod nic_mmap.ko
sudo ./read_mac

sudo dmesg | tail -5
ls -l /dev/nic

sudo rmmod nic_mmap
echo 0 | sudo tee /sys/bus/pci/devices/0000:01:00.0/enable
sudo modprobe ath11k_pci






sudo ./setup_netns.sh cleanup
make
sudo ./setup_netns.sh

sudo ip link set dev xdp1 xdpdrv obj xdp_test_prog.o sec xdp
sudo bpftool net show dev xdp1
sudo ip netns exec ns_gen ping -c 10 10.10.0.2
sudo ethtool -S xdp1




sudo insmod net_driver.ko
ip link

sudo ip link set eth0 up
gcc net_test.c -o net_test
sudo ./net_test eth0
sudo dmesg | grep -E 'demo_nic|len = 25'
ip -s link show eth0
sudo ip link set eth0 down
sudo rmmod net_driver




sudo insmod hellopci.ko

sudo dmesg | grep -E 'Load driver|BAR[0-9] phys|data\[|demo_nic'
ls /sys/bus/pci/drivers/foo8169
ip link
cat ~/lspci_before.txt | grep -E 'Region|Memory at'

sudo ip link set eth0 up
cat /sys/bus/pci/devices/0000:01:00.0/tx_packets
sudo ./net_test eth0
cat /sys/bus/pci/devices/0000:01:00.0/tx_packets
echo 1 | sudo tee /sys/bus/pci/devices/0000:01:00.0/reset
cat /sys/bus/pci/devices/0000:01:00.0/tx_packets

sudo rmmod hellopci
sudo dmesg | tail -3
sudo modprobe ath11k_pci
