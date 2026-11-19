# Lab4 规格与提示词

这次开发由“参照 Lab3 完成 Lab4”的总指令发起。以下四段式提示词按本次实现和验证整理，可用于复现。实际调试经过见[实验报告](report.md)。

## 模块一　虚拟内存页操作

```text
[PROMPT] 补全 pmm.c 的 page_insert 和 page_remove，复用 Lab2 的物理页分配器。
[RELY] get_pte 按 Sv39 定位叶 PTE。Page 记录引用计数，已有 pte_create、page_ref_inc、page_ref_dec 及 tlb_invalidate。
[GUARANTEE] 空映射可重复删除。同页重复插入只更新权限。替换不同的页时增减对应引用，最后一个映射移除后归还物理页。
[SPECIFICATION] 查找或创建叶 PTE，分配失败时返回 -E_NO_MEM 并释放本次新增的中间页表页。成功写入或清除叶 PTE 后执行地址级 TLB 刷新。通过 PMM 自检和评分用例。
```

## 模块二　进程创建与初始化

```text
[PROMPT] 补全 proc.c 中的 alloc_proc、proc_init、kernel_thread、do_fork、copy_thread 和 copy_mm。
[RELY] 已有 PCB、进程链表、PID 哈希表、内核栈管理、forkret 和 kernel_thread_entry。Lab3 已经实现 trapframe 恢复。
[GUARANTEE] PID 0 的 idleproc 使用启动栈并成为 current。PID 1 的 initproc 可被调度，父进程是 idleproc。创建失败时回收已分配的资源。
[SPECIFICATION] 将入口和参数放入初始 trapframe 的 s0、s1。将 context.ra 设为 forkret，context.sp 指向新栈上的 trapframe。在关中断期间分配 PID、登记新线程并将其设为就绪。内核线程共享启动页表，copy_mm 返回成功。
```

## 模块三　调度与上下文切换

```text
[PROMPT] 补全 cpu_idle、schedule、proc_run 和 switch_to。
[RELY] 进程链表以创建顺序排列。struct context 的字段依次是 ra、sp、s0–s11。local_intr_save/restore 维护进入临界区前的状态。
[GUARANTEE] 从当前线程的后继开始选择就绪线程，必要时绕回表头。无就绪线程时选择 idleproc。当前线程无需切换时避免重复切换。
[SPECIFICATION] 调度时清除当前线程的 need_resched，更新被选线程的 runs。proc_run 在关中断期间更新 current，将新线程页表的物理页号写入 Sv39 satp，刷新 TLB 后切换寄存器。switch_to 使用两个 context 指针保存旧线程并恢复新线程的 ra、sp、s0–s11。验证 initproc 能打印消息，且两个评分线程都能运行。
```
