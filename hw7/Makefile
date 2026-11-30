.PHONY: all clean tar

all: container rootfs

container: container.c
	gcc -Wall -Wextra -O2 container.c -o container

rootfs:
	$(MAKE) -C busybox defconfig
	sed -i 's/^# CONFIG_STATIC is not set$$/CONFIG_STATIC=y/' busybox/.config
	sed -i 's/^CONFIG_TC=y$$/# CONFIG_TC is not set/' busybox/.config
	$(MAKE) -C busybox -j$$(nproc) CONFIG_PREFIX=$(CURDIR)/rootfs install
	mkdir -p rootfs/proc

clean:
	rm -rf container rootfs *.tar

tar: 
	tar -czf container.tar container.c Makefile

