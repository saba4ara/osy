ALL = hello pagefault

CC = gcc
CFLAGS = -g -Og -Wall -ffreestanding -fno-stack-protector -fno-pic -fno-asynchronous-unwind-tables -Ilib
ASFLAGS = -g
LDFLAGS = -nostdlib -static -no-pie -Wl,--build-id=none -Wl,--gc-sections -Wl,-z,max-page-size=0x1000 -Wl,-Map=$@.map

all: $(ALL)

clean:
	rm -f $(ALL) libc.a $(wildcard *.o) $(wildcard lib/*.o) $(wildcard *.map)

# Userspace

LIB_OBJ = start.o stdio.o string.o
libc.a: $(LIB_OBJ:%=lib/%)
	ar rcs $@ $^

# Add mem_alloc to libc, if it exists
ifneq ($(wildcard mem_alloc.c),)
libc.a: mem_alloc.o
endif

%: %.o libc.a linker.ld
	$(CC) $(CFLAGS) $(LDFLAGS) -Wl,-Tlinker.ld $(filter %.o %.a,$^) -o $@

# Disable built-in rules

%: %.c
%: %.o
