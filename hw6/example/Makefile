CFLAGS=-g -Wall -O2 -U_FORTIFY_SOURCE -fno-stack-protector -z execstack

# all: overflow exit exit.bin 
all: exit exit.bin 

# overflow: overflow.c
# 	gcc $(CFLAGS) -o $@ $<

exit: exit.o
	ld -o $@ $<

exit.o: exit.s
	as -o $@ $<

%.bin: %
	objcopy -O binary --only-section=.text $< $@

clean:
	rm -f overflow exit exit.o exit.bin
 
