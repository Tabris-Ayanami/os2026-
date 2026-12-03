#include <unistd.h>
#include <proc.h>
#include <syscall.h>
#include <trap.h>
#include <stdio.h>
#include <pmm.h>
#include <assert.h>


#include <error.h>
#include <vmm.h>

//lab5 function1 2412953
static int sys_exit(uint64_t arg[]) { return do_exit(arg[0]); }
static int sys_fork(uint64_t arg[]) { return do_fork(0, current->tf->gpr.sp, current->tf); }
static int sys_wait(uint64_t arg[]) { return do_wait(arg[0], (int *)arg[1]); }
static int sys_exec(uint64_t arg[])
{
    return do_execve((const char *)arg[0], arg[1], (unsigned char *)arg[2], arg[3]);
}
static int sys_yield(uint64_t arg[]) { return do_yield(); }
static int sys_kill(uint64_t arg[]) { return do_kill(arg[0]); }
static int sys_getpid(uint64_t arg[]) { return current->pid; }
static int sys_putc(uint64_t arg[]) { cputchar((char)arg[0]); return 0; }

static int sys_pgdir(uint64_t arg[])
{
    struct mm_struct *mm = current->mm;
    if (mm == NULL) return -E_INVAL;
    list_entry_t *head = &mm->mmap_list;
    for (list_entry_t *le = list_next(head); le != head; le = list_next(le)) {
        struct vma_struct *vma = le2vma(le, list_link);
        for (uintptr_t start = vma->vm_start; start < vma->vm_end;) {
            pte_t *pte = get_pte(mm->pgdir, start, 0);
            uint32_t flags = pte ? (*pte & (PTE_USER | PTE_COW)) : 0;
            uintptr_t end = start + PGSIZE;
            while (end < vma->vm_end) {
                pte = get_pte(mm->pgdir, end, 0);
                if ((pte ? (*pte & (PTE_USER | PTE_COW)) : 0) != flags) break;
                end += PGSIZE;
            }
            cprintf("  %p..%p %c%c%c%c%s\n", start, end, flags & PTE_U ? 'u' : '-',
                    flags & PTE_R ? 'r' : '-', flags & PTE_W ? 'w' : '-',
                    flags & PTE_X ? 'x' : '-', flags & PTE_COW ? " cow" : "");
            start = end;
        }
    }
    return 0;
}

static int (*syscalls[])(uint64_t arg[]) = {
    [SYS_exit]              sys_exit,
    [SYS_fork]              sys_fork,
    [SYS_wait]              sys_wait,
    [SYS_exec]              sys_exec,
    [SYS_yield]             sys_yield,
    [SYS_kill]              sys_kill,
    [SYS_getpid]            sys_getpid,
    [SYS_putc]              sys_putc,
    [SYS_pgdir]             sys_pgdir,
};

#define NUM_SYSCALLS        ((sizeof(syscalls)) / (sizeof(syscalls[0])))

void syscall(void)
{
    struct pushregs *r = &current->tf->gpr;
    uintptr_t number = r->a0;
    uint64_t args[] = {r->a1, r->a2, r->a3, r->a4, r->a5};
    int ret = -E_INVAL;
    if (number < NUM_SYSCALLS && syscalls[number] != NULL)
        ret = syscalls[number](args);
    r->a0 = ret;
}
