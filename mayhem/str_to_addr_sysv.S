/* Adapter around thcrap's vectorcall assembly (thcrap/src/str_to_addr_64.asm, assembled
   unmodified with its symbol renamed to thcrap_str_to_addr_impl).
   clang on Linux does not return the two-__m128i vectorcall struct in XMM0/XMM1: callers pass a
   hidden return buffer in RCX, then base in RDX and str in R8.
   The assembly follows the MS x64 ABI (shadow space) and wants RCX = base, RDX = str and returns value/end pointer in XMM0/XMM1. */
	.intel_syntax noprefix
	.text
	.global str_to_addr_impl, str_to_addr_impl@@16
	.type str_to_addr_impl, @function
str_to_addr_impl:
str_to_addr_impl@@16:
	/* 32 bytes of Windows shadow space (the assembly stores to [RSP+8]) + the saved buffer
	   pointer + 8 bytes of padding to keep the call 16-byte aligned. */
	sub	rsp, 40
	mov	[rsp+32], rcx
	mov	rcx, rdx
	mov	rdx, r8
	/* The assembly's failure path (a first character that is not a digit) leaves XMM1 unset,
	   while its header documents returning the original string pointer. Preset it so the end
	   pointer is that pointer rather than whatever XMM1 held. */
	movq	xmm1, rdx
	call	thcrap_str_to_addr_impl
	mov	rcx, [rsp+32]
	add	rsp, 40
	movdqu	[rcx], xmm0
	movdqu	[rcx+16], xmm1
	mov	rax, rcx
	ret
