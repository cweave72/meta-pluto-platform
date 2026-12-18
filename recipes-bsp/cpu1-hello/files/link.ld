/*
 * cpu1-hello memory layout.
 *
 * The program runs from the CPU1 reserved memory area in the AMP device tree
 * (zynq-pluto-sdr-revb-amp.dts): 0x1f000000, 16 MB. The last 4 KB page
 * (0x1ffff000) is the status block that Linux reads. The program does not
 * link into that page.
 */
ENTRY(_start)

MEMORY
{
	CPU1 (rwx) : ORIGIN = 0x1f000000, LENGTH = 0x00fff000
}

SECTIONS
{
	.text : {
		KEEP(*(.text.start))
		*(.text*)
	} > CPU1

	.rodata : ALIGN(4) {
		*(.rodata*)
	} > CPU1

	/* remoteproc reads this section from the ELF file. */
	.resource_table : ALIGN(8) {
		KEEP(*(.resource_table))
	} > CPU1

	.data : ALIGN(4) {
		*(.data*)
	} > CPU1

	.bss (NOLOAD) : ALIGN(4) {
		__bss_start = .;
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		__bss_end = .;
	} > CPU1

	.stack (NOLOAD) : ALIGN(8) {
		. += 0x1000;
		__stack_top = .;
	} > CPU1

	/DISCARD/ : {
		*(.ARM.exidx*)
		*(.ARM.extab*)
		*(.comment)
		*(.note*)
	}
}
