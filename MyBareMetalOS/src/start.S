// -------------------------------- start.S --------------------------------
//
// Purpose:
// Prepare the Raspberry Pi CPU before executing the C program.
//
// 1. Identify the CPU core.
// 2. Stop unused CPU cores.
// 3. Initialize the stack pointer.
// 4. Clear the BSS memory section.
// 5. Execute the main() function.
//
// -------------------------------------------------------------------------


// Place startup code in the boot section.
// The location of this section is determined by link.ld.
.section ".text.boot"

// Make the _start symbol accessible to the linker.
.global _start

// Entry point of the bare-metal operating system.
_start:

    // ---------------- STEP 1: IDENTIFY CPU CORE ----------------

    // Read the Multiprocessor Affinity Register into x1.
    // MPIDR_EL1 contains information about the CPU core ID.
    mrs     x1, mpidr_el1

    // Extract the lowest two bits to obtain the core ID.
    // #3 = 0b11
    // Core 0 = 00
    // Core 1 = 01
    // Core 2 = 10
    // Core 3 = 11
    and     x1, x1, #3

    // CBZ = Compare and Branch if Zero.
    // If x1 == 0, jump forward to label 2.
    // Only CPU core 0 continues executing the OS.
    cbz     x1, 2f


    // ---------------- STEP 2: STOP UNUSED CORES ----------------

    // CPU cores 1, 2 and 3 enter this loop.
1:

    // WFE = Wait For Event.
    // Put the CPU core into a waiting state.
    wfe

    // Branch backward to label 1.
    // Keep unused CPU cores in the waiting loop.
    b       1b


    // ---------------- STEP 3: INITIALIZE STACK -----------------

    // Only CPU core 0 reaches this section.
2:

    // Load the memory address of _start into register x1.
    ldr     x1, =_start

    // Initialize the Stack Pointer (SP).
    // The stack starts at the address of _start
    // and grows downward toward lower memory addresses.
    //
    // The stack is used for:
    // - Local variables
    // - Function calls
    // - Saving registers
    mov     sp, x1


    // ---------------- STEP 4: CLEAR BSS SECTION ----------------

    // BSS contains uninitialized global and static variables.
    // These variables must initially contain zero.

    // Load the starting address of the BSS section.
    // __bss_start is defined in the linker script.
    ldr     x1, =__bss_start

    // Load the BSS size into the 32-bit register w2.
    // This loop expects __bss_size to represent
    // the number of 8-byte blocks to clear.
    ldr     w2, =__bss_size


    // Start of the BSS clearing loop.
3:

    // If w2 == 0, there is nothing left to clear.
    // Jump forward to label 4.
    cbz     w2, 4f

    // XZR is the 64-bit zero register.
    // Store 8 bytes of zero at the address held in x1.
    // After storing, increment x1 by 8 bytes.
    //
    // Equivalent operation:
    // *(uint64_t *)x1 = 0;
    // x1 = x1 + 8;
    str     xzr, [x1], #8

    // Decrease the remaining block count by 1.
    // Equivalent to w2 = w2 - 1.
    sub     w2, w2, #1

    // CBNZ = Compare and Branch if Not Zero.
    // If w2 != 0, jump backward to label 3
    // and continue clearing the BSS section.
    cbnz    w2, 3b


    // ---------------- STEP 5: EXECUTE C PROGRAM ----------------

4:

    // BL = Branch with Link.
    // Jump to the main() function defined in main.c.
    // Save the return address in the Link Register (x30).
    bl      main


    // ---------------- STEP 6: FAILSAFE -------------------------

    // Normally, main() should never return in a bare-metal OS.
    // If main() returns, jump backward to label 1
    // and put CPU core 0 into the waiting loop.
    b       1b