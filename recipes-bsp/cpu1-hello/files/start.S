/*
 * cpu1-hello start code.
 *
 * zynq_cpun_start() resets CPU1 and jumps to _start. At this point the MMU
 * and the caches are off. The program keeps them off. The program does not
 * write the GIC, SCU, L2 cache controller, or SLCR: Linux owns them.
 */
	.syntax unified
	.arm
	.fpu	vfpv3

	.section .text.start, "ax"
	.global	_start
_start:
	/* SVC mode. Mask IRQ and FIQ. */
	cpsid	if
	msr	cpsr_c, #0xd3

	/* Enable VFP and NEON (full access to CP10 and CP11). The compiler
	 * can use VFP registers for hard-float code. */
	mrc	p15, 0, r0, c1, c0, 2
	orr	r0, r0, #(0xf << 20)
	mcr	p15, 0, r0, c1, c0, 2
	isb
	mov	r0, #0x40000000		/* FPEXC.EN */
	vmsr	fpexc, r0

	ldr	sp, =__stack_top

	/* Clear .bss. */
	ldr	r0, =__bss_start
	ldr	r1, =__bss_end
	mov	r2, #0
1:	cmp	r0, r1
	strlo	r2, [r0], #4
	blo	1b

	bl	main

	/* main() does not return. If it does, stop here. */
2:	wfe
	b	2b
