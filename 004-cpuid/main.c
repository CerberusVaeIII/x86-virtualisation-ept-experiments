#include<stdio.h>
#include<cpuid.h>
#include<stdbool.h>
#include<stdint.h>

/* In this experiment, we will inspect some relevant CPU capabilities required for virtualisation 
 * using the cpuid instruction provided in assembly by the x86_64 architecture. The supported technologies we are
 * looking for are VMX, SMX and whether we're running under a hypervisor. Other information may become valuable as 
 * we go on. For now, all values are stored in bits in the ECX register when calling the cpuid instruction with 
 * EAX = 1, and their bitmasks are defined in the enum below.
 */
enum {
    CPUID_FEAT_ECX_VMX = 1u << 5,
    CPUID_FEAT_ECX_SMX = 1u << 6,
    CPUID_FEAT_ECX_HYPERVISOR = 1u << 31
};

/* One first way is to use gcc's cpuid.h header. It provides a slightly simpler interface through which to call
 * the cpuid instruction, and retrieve the register contents. Unneeded registers can be passed to a dump variable
 * named none. We find out if the feature is reported as positive by performing bitwise AND on the register with
 * the respective mask from the enum.
 */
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

static bool is_under_hypervisor(void) {
    uint32_t none, ecx;
    __get_cpuid(1, &none, &none, &ecx, &none);
    //printf("%d\n", ecx);
    return ecx & CPUID_FEAT_ECX_HYPERVISOR;
}

/* If instead we want to use inline assembly, the following implementation addresses that. For simplicity's sake, 
 * it is hardcoded to only use the cpuid functionality when EAX = 1. If you want to read about what the other EAX
 * values return, read up on this at https://www.felixcloutier.com/x86/cpuid
 */
static void cpuid(uint32_t *ebx, uint32_t *ecx, uint32_t *edx) {
    uint32_t eax = 1;

    __asm__ volatile (
        "cpuid"
        : "+a" (eax),
          "=b" (*ebx),
          "=c" (*ecx),
          "=d" (*edx)
    );
}

static bool asm_vmx(void) {
    uint32_t eax = 1;
    uint32_t ebx, ecx, edx;

    cpuid(&ebx, &ecx, &edx);
    return ecx & CPUID_FEAT_ECX_VMX;
}

static bool asm_smx(void) {
    uint32_t eax = 1;
    uint32_t ebx, ecx, edx;
    cpuid(&ebx, &ecx, &edx);
    return ecx & CPUID_FEAT_ECX_SMX;
}

static bool asm_under_hypervisor(void) {
    uint32_t eax = 1;
    uint32_t ebx, ecx, edx;
    cpuid(&ebx, &ecx, &edx);
    return ecx & CPUID_FEAT_ECX_HYPERVISOR;
}

int main() {
    if (is_vmx()) printf("VMX supported!\n");
    else printf("VMX not supported!\n");

    if (is_smx()) printf("SMX supported!\n");
    else printf("SMX not supported!\n");

    if (is_under_hypervisor()) printf("You are trapped...\n");
    else printf("Not running under a hypervisor\n");

    if (asm_vmx()) printf("VMX supported, now with inline assembly!\n");
    else printf("VMX not supported!\n");

    if (asm_smx()) printf("SMX supported, now with inline assembly!\n");
    else printf("SMX not supported!\n");

    if (asm_under_hypervisor()) printf("Assembly says you're under a hypervisor!\n");
    else printf("Assembly says you're not under a hypervisor!\n");
    return 0;
}
