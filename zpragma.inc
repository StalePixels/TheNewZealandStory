// The stack is at the top of main memory, below the banks at 0xC000.
#pragma output REGISTER_SP = 0xBFE0
#pragma output CLIB_MALLOC_HEAP_SIZE = 0
#pragma output CLIB_STDIO_HEAP_SIZE = 0
#pragma output CLIB_EXIT_STACK_SIZE = 1
// The code of a bank runs at 0xC000, and its addresses have no page number in
// them, as banks.mk does it for the 8K pages. Without this, z80asm warns
// "integer range" for each array in a bank (z88dk PR 3217).
#pragma define CRT_ORG_BANK_16 = 0xC000
#pragma define CRT_ORG_BANK_17 = 0xC000
#pragma define CRT_ORG_BANK_18 = 0xC000
// The rules are in two banks at the same time: `rules` at 0xC000 and `acts` at
// 0x0000, so each one can call the other.
#pragma define CRT_ORG_BANK_19 = 0x0000
