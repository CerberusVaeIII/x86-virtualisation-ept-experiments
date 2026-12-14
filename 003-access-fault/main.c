#include<sys/mman.h>
#include<unistd.h>
#include<stdio.h>
#include<stdlib.h>
#include<inttypes.h>
#include<signal.h>
#include<string.h>

/* 
 * Intentional segmentation fault on a page without write permissions or outright deallocated.
 * Examining or modifying the disposition of a signal other than SIGKILL and SIGSTOP is done with the sigaction() function, which uses
 * a struct sigaction and a user-defined void handler function to redefine the system's behaviour in case
 * the signal given as first argument is intercepted. More details can be found under the man page for
 * sigaction(2). Run man sigaction.
 */

// Handler function. This function is structured after struct sigaction's second field, sa_sigaction, which takes three arguments:
// The numeric signal, the information struct for the intercepted signal, and a context argument. 
// In this handler, the only thing we do is check if the signal code is either of:
// SEGV_ACCERR -- Access error. In our case, due to lacking write permissions.
// SEGV_MAPERR -- Address not mapped. Mapping error.
static void handler(int sig, siginfo_t* info, void* context) {
    char* buf1 = "Code is SEGV_ACCERR\n";
    char* buf2 = "Code is SEGV_MAPERR\n";

    // write and strlen are async-signal-safe. 
    if(info->si_code == SEGV_ACCERR) 
        write(STDERR_FILENO, buf1, strlen(buf1));
    else write(STDERR_FILENO, buf2, strlen(buf2));
    //raise(SIGSEGV); //this won't work. You need to work with sa_mask if you want the original segmentation fault to go through. 
    _exit(EXIT_SUCCESS);
}

int main() {
    // We use an anonymous virtual memory mapping like in experiments 001 and 002.
    uint8_t* addr = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); 

    if(addr == MAP_FAILED) {
        perror("Page unallocated.");
        return 1;
    }

    *addr = 0xff;
    printf("I did this.\n"); // Print debugging! As seen in experiment 002, the page receives a PFN only on demand,
                             // like the write above. But for the purpose of this experiment, we don't care as much and won't be checking it.

    if(mprotect(addr, 4096, PROT_READ) == -1){ // Update the protection flags. Only PROT_READ here, so there will no longer be write access.
        perror("Changing protections failed");
        return 1;
    }

    struct sigaction act = { 0 }; // Define the new sigaction structure that defines the new action.

    act.sa_flags = SA_SIGINFO; // Collect information on the signal
    act.sa_sigaction = &handler; // Use our defined handler function as the designated action for the signal
    sigemptyset(&act.sa_mask);

    if (sigaction(SIGSEGV, &act, NULL) == -1) { // Here we define which signal we bind the struct to. In our case, either
                                                // writing without permissions or writing to a deallocated page both represent
                                                // a segmentation fault, aka SIGSEGV.
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    munmap(addr, 4096); //comment this out to get SEGV_ACCERR. Remove memory mapping pointed to by addr, which makes the subsequent write
                        // be a mapping error instead of an access error.
    addr[1] = 0xff;

    printf("I did this as well!\n");

    printf("Written at position 1: %" PRIx8 "\n", addr[1]);
    return 0; // no more hexadecimals
}
