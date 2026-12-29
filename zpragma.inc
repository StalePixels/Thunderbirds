// The stack is at the top of main memory, below the banks at 0xC000.
#pragma output REGISTER_SP = 0xBFE0
#pragma output CLIB_MALLOC_HEAP_SIZE = 0
#pragma output CLIB_STDIO_HEAP_SIZE = 0
#pragma output CLIB_EXIT_STACK_SIZE = 1
// The code banks at the address where they run. Without this, z80asm warns
// "integer range" for each index into an array of a bank (z88dk PR #3217).
#pragma define CRT_ORG_BANK_16 = 0xC000
#pragma define CRT_ORG_BANK_17 = 0xC000
#pragma define CRT_ORG_BANK_18 = 0xC000
