CFLAGS=-g -Wall -O2 -U_FORTIFY_SOURCE -fno-stack-protector -z execstack

all: overflow pwn pwn.bin

pwn: pwn.S
	$(CC) -nostdlib -static $< -o $@

pwn.bin: pwn
	objcopy -O binary --only-section=.text $< $@

clean:
	rm -f overflow pwn pwn.bin
