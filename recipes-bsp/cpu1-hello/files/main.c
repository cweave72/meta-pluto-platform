// SPDX-License-Identifier: MIT
/*
 * cpu1-hello: bare-metal test program for Zynq CPU1.
 *
 * The program writes a status block in the last page of the CPU1 memory
 * area. Linux reads and writes the block through /dev/mem, for example:
 *
 *   fpga_reg -n 4 0x1ffff000        read the block
 *   fpga_reg 0x1ffff008 0x12345678  write the command word
 *
 * Status block:
 *   0x0  magic    0x43505531 ("CPU1"), CPU1 writes it at start
 *   0x4  counter  CPU1 increments it in the main loop
 *   0x8  command  Linux writes it
 *   0xc  response CPU1 writes the inverse of the command word
 */
#include <stdint.h>

#define STATUS_BASE	0x1ffff000u
#define STATUS_MAGIC	0x43505531u	/* "CPU1" */
#define LOOP_DELAY	1000000u

struct status_block {
	volatile uint32_t magic;
	volatile uint32_t counter;
	volatile uint32_t command;
	volatile uint32_t response;
};

#define STATUS ((struct status_block *)STATUS_BASE)

/*
 * remoteproc resource table: version 1, no entries. A table is optional for
 * the zynq-remoteproc module. Zephyr programs supply one with entries.
 */
struct resource_table {
	uint32_t ver;
	uint32_t num;
	uint32_t reserved[2];
};

__attribute__((section(".resource_table"), used, aligned(8)))
const struct resource_table resource_table = {
	.ver = 1,
	.num = 0,
};

static void delay(uint32_t loops)
{
	while (loops--)
		__asm__ volatile ("nop");
}

int main(void)
{
	STATUS->counter = 0;
	STATUS->command = 0;
	STATUS->response = ~0u;
	STATUS->magic = STATUS_MAGIC;

	for (;;) {
		STATUS->response = ~STATUS->command;
		STATUS->counter++;
		delay(LOOP_DELAY);
	}
}
