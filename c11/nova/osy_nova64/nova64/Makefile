QEMU	?= qemu-system-x86_64
ROOT	?= user/hello
KERNEL	:= kern/build-x86_64/x86_64-nova

# Show everything on a terminal
DISPLAY = -display none -serial mon:stdio

## GUI can show the monitor (Ctrl-Alt-2) and terminal the serial line
# DISPLAY = -display gtk -serial stdio

QEMU_ARGS = -m 128 -no-reboot $(DISPLAY) -kernel $(KERNEL).elf -initrd $(ROOT)

.PHONY: c compile r run rd run-debug dk debug-kernel du debug-user cl clean brute

c compile :
	$(MAKE) -C user
	$(MAKE) -C kern

r run : compile
	@echo
	@echo "*** Press 'Ctrl-a h' for keyboard help ***"
	$(QEMU) $(QEMU_ARGS)

rd run-debug : compile
	$(QEMU) $(QEMU_ARGS) -s -S

dk debug-kernel :
	gdb -ex 'target remote :1234' -ex 'break bootstrap' -ex 'continue' $(KERNEL)

du debug-user :
	gdb -ex 'target remote :1234' -ex 'break main' -ex 'continue' $(ROOT)

cl clean :
	$(MAKE) -C kern clean
	$(MAKE) -C user clean

# Archive with files to upload to BRUTE
brute :
	tar czf nova-brute.tgz kern/src/ec_syscall.cpp $(wildcard user/mem_alloc.c)
	@echo "Upload nova-brute.tgz to BRUTE"
