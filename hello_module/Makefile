obj-m += char_driver.o
obj-m += net_driver.o
obj-m += hellopci.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
	gcc -o test_app test_app.c
	gcc -o net_test net_test.c

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
	rm -f test_app net_test