#include <ulib.h>
#include <stdio.h>
#include <error.h>

// Different pages exercise user writes and kernel writes through waitpid.
static volatile int value __attribute__((aligned(4096))) = 11;
static int status __attribute__((aligned(4096))) = 7;
static const volatile char *readonly = "read only";

int main(void)
{
    int child = fork();
    assert(child >= 0);
    if (child == 0) {
        assert(value == 11);
        print_pgdir();
        value = 22;
        int grandchild = fork();
        assert(grandchild >= 0);
        if (grandchild == 0) {
            value = 33;
            exit(33);
        }
        assert(waitpid(grandchild, &status) == 0 && status == 33 && value == 22);
        exit(22);
    }
    int result;
    assert(waitpid(child, &result) == 0 && result == 22);
    assert(value == 11 && status == 7);
    value = 44;
    child = fork();
    assert(child >= 0);
    if (child == 0) {
        *(volatile char *)readonly = 'x';
        exit(1);
    }
    assert(waitpid(child, &result) == 0 && result == -E_KILLED);
    assert(*readonly == 'r' && value == 44);
    cprintf("cowtest pass: nested fork, isolated writes, kernel copyout, read-only text.\n");
    return 0;
}
