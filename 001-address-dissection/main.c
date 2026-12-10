#include<sys/mman.h>
#include<stdio.h>
#include<stdint.h>
#include<inttypes.h>
/* 
 * Learned x86_64 virtual address structure. On my Core 7 240H, paging is four-layered,
 * meaning the bottom 48 bits are used as follows: 12 for the offset, 9 for the page table entry,
 * 9 for the paging directory, 9 for the paging directory pointer table, and 9 for the level 4 page-map table.
 *
 * The exercise does nothing more than allocate a single arbitrary memory page, and extracts these sections 
 * from the returned pointer. The printf formats are important, providing zero-padded hexadecimal outputs 
 * to ensure accurate per-entry data.
 */
int main () { // Arguments not required... this time.
    /* Allocate an arbitrary page. With the first argument NULL, the kernel picks where this virtual address goes
     * The second argument specifies the length of the memory mapping. In this case, it is exactly one page; 4 KiB.
     * The third argument specifies permitted operations with the allocated memory. Without PROT_WRITE, this memory is never mapped to physical memory.
     * Try to uncomment the line below and see what happens.
     * The fourth argument. MAP_PRIVATE means other processes cannot interact with its memory. MAP_ANONYMOUS means it is not backec by a file.
     * The fifth argument specifies a file descriptor. At -1, it means the memory does not correspond to any kernel-managed files. Hand-in-hand with MAP_ANONYMOUS.
     * The sixth argument specifies the offset within the mapping the pointer should point to. At 0, addr will point to the beginning of the page.
     */
    uint8_t* addr = mmap(NULL, 4096, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (addr == MAP_FAILED) return 1;

    // addr[1] = 0xFF; 

    uintptr_t ptr = (uintptr_t)addr;

    // Extracting all sections of the address as described.
    uint64_t extension = ptr >> 48;
    uint64_t pml4 = (ptr >> 39) & 0x1ff;
    uint64_t pdpt = (ptr >> 30) & 0x1ff;
    uint64_t pd = (ptr >> 21) & 0x1ff;
    uint64_t pt = (ptr >> 12) & 0x1ff;
    uint64_t offset = ptr & 0xfff;

    uintptr_t ptr_max = ptr + 0xfff;

    printf("Pointer allocated is: 0x%016" PRIxPTR "\n", ptr);

    // Printing with zero-padding
    printf("Canonical extension: 0x%04" PRIx64 "\n"
            "PML4 index: 0x%03" PRIx64 "\n"
            "PDPT index: 0x%03" PRIx64 "\n"
            "PD index: 0x%03" PRIx64 "\n"
            "PT index: 0x%03" PRIx64 "\n"
            "Page offset: 0x%03" PRIx64 "\n", 
            extension, pml4, pdpt, pd, pt, offset);

    printf("Maximum usable address in page: 0x%016" PRIxPTR "\n", ptr_max);

    munmap(addr, 4096); //unallocate the memory page
    return 0x0;
}

