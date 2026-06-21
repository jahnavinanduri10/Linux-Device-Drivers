#obj-m += proc_write.o
#obj-m += proc_modify.o
obj-m += proc_read_write.o
all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
