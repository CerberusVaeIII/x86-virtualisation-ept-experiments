#include<stdio.h>
#include<stdlib.h>
#include<fcntl.h>
#include<unistd.h>
#include<cpuid.h>
#include<stdint.h>
#include<inttypes.h>

/*
 * In this experiment, we explore Model Specific Registers using a kernel interface.
 * Enabling the interface requires elevated permissions, so make sure to run the resulting
 * binary with sudo. I promise this isn't malware!
 *
 * This experiment deliberately only explores one Model Specific Register (MSR), 
 * namely the Intel IA32_VMX_EPT_VPID_CAP at address 0x48c. Other relevant registers
 * to implementing an EPT based hypervisors include, but are not limited to:
 * IA32_FEATURE_CONTROL     | 0x3A
 * IA32_VMX_BASIC           | 0x480
 * IA32_VMX_CR0_FIXED0/1	| 0x486–0x487
 * IA32_VMX_CR4_FIXED0/1	| 0x488–0x489
 * IA32_VMX_PROCBASED_CTLS2	| 0x48B
 */

enum { // Reuse experiment 004's cpuid implementation to inspect whether the CPU supports VMX and SMX.
    CPUID_FEAT_ECX_VMX = 1u << 5,
    CPUID_FEAT_ECX_SMX = 1u << 6,
    CPUID_FEAT_ECX_HYPERVISOR = 1u << 31
};

static void get_msr(void) { // Load the MSR kernel module. This is the part of this all that requires sudo. You could
                            // technically run this separately with sudo, then compile a version of this without this command that
                            // works without escalated privileges.
    const char* cmd = "modprobe msr";
    system(cmd);
}

static bool is_vmx(void) {
    uint32_t none, ecx;
    __get_cpuid(1, &none, &none, &ecx, &none);
    return ecx & CPUID_FEAT_ECX_VMX;
}

static bool is_smx(void) {
    uint32_t none, ecx;
    __get_cpuid(1, &none, &none, &ecx, &none);
    return ecx & CPUID_FEAT_ECX_SMX;
}

int main() {
    get_msr();

    int fd = open("/dev/cpu/0/msr", O_RDONLY); // /dev/cpu/0/msr is where this stuff lives. Each MSR then lives at a certain address.
                                               // Generate an interface for it through a file descriptor and check whether it was created
                                               // correctly.
    if (fd == -1) {
        perror("MSR not loaded");
        return 1;
    }
    printf("MSR open!\n");

    if(!(is_smx() || is_vmx())) {
        perror("VMX or SMX not supported");
        return 1;
    }

    uint64_t msr_entry;

    if(pread(fd, &msr_entry, sizeof(uint64_t), 0x48c) != sizeof(uint64_t)) { // Similar to /proc/self/pagemap.
                                                                             // We access our MSR data through the fd, and put the 64 bit
                                                                             // value living at the desired address (in this case 0x48c)
                                                                             // into a 64 bit integer. 
        perror("Failed");
        return 1;
    }

    uint64_t bitmask = 0x7300c1; // Create a bitmask to inspect a couple relevant bits within the entry.
                                 // These bits are NOT the only relevant information within IA32_VMX_EPT_VPID_CAP,
                                 // and they contain the following information:
                                 // Bit 0: Execute-only EPT mappings
                                 // Bit 6: Four level EPT paging
                                 // Bit 7: Five level EPT paging
                                 // Bit 16: 2 MiB page support
                                 // Bit 17: 1 GiB page support
                                 // Bit 21: Accessed and dirty flags support for EPT
                                 // Bit 22: Advanced VM exit information for EPT violations 
                                 // All information is available under Intel's systems programming manual, at page 210 of volume 
                                 // 3D, part 4.
    msr_entry = msr_entry & bitmask;

    printf("Ox%016" PRIx64 "\n", msr_entry);

    close(fd);
    return 0;
}

