obj-m = silverback.o

ccflags-y += -fcf-protection=branch

KCFLAGS="-fcf-protection=branch"
EXTRA_CFLAGS += -fcf-protection=branch

all:
	make -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) modules
clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean