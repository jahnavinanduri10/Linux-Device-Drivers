#obj-m += wait_driver.o
obj-m += wait_driver_modify.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	 make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean

