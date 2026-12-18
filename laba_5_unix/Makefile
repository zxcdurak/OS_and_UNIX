obj-m += zerodev.o

KDIR ?= $(HOME)/wsl-kernel
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) LOCALVERSION= modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) LOCALVERSION= clean