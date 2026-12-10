#include<sys/mman.h>
#include<stdio.h>
#include<stdint.h>
#include<inttypes.h>
#include<fcntl.h>
#include<unistd.h>
/* 
 * This exercise delves into virtual-to-physical address translation with the Linux kernel's /proc/self/pagemap interface.
 * The below experiment requires CAP_SYS_ADMIN to grant access to the process's pagemap. Run as sudo.
 */
int main () { // Arguments not required... this time.
    /* Using an anonymous virtual memory mapping like in experiment 001, only now with write permissions, we will inspect its physical backing.
     */
    uint8_t* addr = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (addr == MAP_FAILED) return 1;

    int fd = open("/proc/self/pagemap", O_RDONLY); // under a more complex implementation, the file path is "/proc/<PID>/pagemap"

    if (fd == -1) {
        perror("Failed to open pagemap");
        return 1;
    }
    
    // A process's pagemap exposes one 64-bit entry per virtual page,
    // containing information about its mapping and residency.
    // It is structured as follows: Bit 63 -- Page exists, Bit 62 -- Page swapped, Bits 61-55 -- Flags, Bits 54-0 Physical Frame Number
    // if present, swap information if swapped.
    // The Physical Frame Number is what we care for. 
    // The PFN identifies the physical page frame backing
    // the corresponding virtual page.
    // We obtain this entry based on our virtual address's Virtual Page Number, which corresponds to its own address without the offset.
    uint64_t vpn = (uintptr_t)addr >> 12; // drop the offset in the page to get the virtual page number.
    off_t offset = vpn * sizeof(uint64_t); // each entry in pagemap occupies 8 bytes.
        
    uint64_t pagemap_entry;
    
    if(pread(fd, &pagemap_entry, sizeof(uint64_t), offset) != sizeof(uint64_t)) { //Obtain the pagemap entry for our allocation.
                                                                                  // Before the first access, this anonymous mapping normally
                                                                                  // has no physical data page assigned due to demand paging.
        fprintf(stderr, "Failed to retrieve pagemap entry for pointer\n");
        return 1;
    }

    uint8_t present = (pagemap_entry >> 63) & 1;
    printf("Page present: %u\n", present); // Check whether the virtual page is currently backed
                                           // by a present physical page.

    printf("Physical map entry before write: 0x%016" PRIx64 "\n", pagemap_entry);

    *(volatile uint8_t *)addr = 0xff; // Write to somewhere in the memory. After that, extract the entry again.

    if(pread(fd, &pagemap_entry, sizeof(uint64_t), offset) != sizeof(uint64_t)) { 
        fprintf(stderr, "Failed to retrieve pagemap entry for pointer\n");
        return 1;
    }

    present = (pagemap_entry >> 63) & 1;
    printf("Page present: %u\n", present); 

    printf("Physical map entry after write: 0x%016" PRIx64 "\n", pagemap_entry);

    // Compute the physical address using the retrieved PFN and
    // the original virtual address's page offset.
    // Paging translates the page number while preserving the offset.
    // This represents the physical mapping at the time of inspection.
    // The physical address is then computed according to the formula:
    // Physical_address = PFN * 4096 + offset
    uint64_t pg_offset = (uintptr_t)addr & 0xfff; // Get the offset.
    uint64_t pfn = pagemap_entry & 0x7fffffffffffff; // Get the PFN, extract the lower 55 bits.

    uint64_t phys_addr = pfn * 4096 + pg_offset; // Compute the physical address.

    printf("Your physical address is: 0x%016" PRIx64 "\n", phys_addr);

    munmap(addr, 4096);
    close(fd);
  
    return 0x0; // flex that you know hexadecimals
}

