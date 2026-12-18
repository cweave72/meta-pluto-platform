# cpu1-hello: bare-metal ELF for Zynq CPU1.
#
# Host build:  make                      (arm-none-eabi-gcc)
# Yocto build: make CC="${CC}" ARCHFLAGS=  (the recipe does this; ${CC}
#              has the machine tune flags)

CROSS_COMPILE ?= arm-none-eabi-
CC := $(CROSS_COMPILE)gcc
ARCHFLAGS ?= -mcpu=cortex-a9 -mfpu=vfpv3 -mfloat-abi=hard
# Extra compiler flags, for example the Yocto debug path map.
EXTRA_CFLAGS ?=

CFLAGS_BM := $(ARCHFLAGS) -O2 -g -Wall -Wextra -ffreestanding -fno-builtin \
	-fno-stack-protector -fno-pie $(EXTRA_CFLAGS)
LDFLAGS_BM := $(ARCHFLAGS) -nostdlib -nostartfiles -static -no-pie \
	-Wl,-T,link.ld -Wl,--build-id=none

TARGET := cpu1-hello.elf
OBJS := start.o main.o

all: $(TARGET)

$(TARGET): $(OBJS) link.ld
	$(CC) $(LDFLAGS_BM) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS_BM) -c -o $@ $<

%.o: %.S
	$(CC) $(CFLAGS_BM) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
