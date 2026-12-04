# Lab4 实验报告 · 进程管理

完成日期为 2026-11-19。小组成员为 2412953 裴家昌、2414006 王璞、2414107 李易洲。三个功能模块按成员分工并分别在代码注释中标注对应学号（沿用的 Lab2/Lab3 代码保留原负责人学号）：

| 成员 | 模块与代码分工（代码注释学号） | 报告与验证分工 |
| --- | --- | --- |
| 2414006 王璞 | 模块一：页表映射维护 `page_insert` / `page_remove`（`pmm.c`，`LAB4 function1 2414006`） | 页表映射与直接映射缺陷排查、扩展思考整理 |
| 2414107 李易洲 | 模块二：内核线程创建 `alloc_proc` / `do_fork` / `copy_thread`（`proc.c`，`LAB4 function2 2414107`） | 线程创建流程、提示词整理与测试验证 |
| 2412953 裴家昌 | 模块三：调度与上下文切换 `schedule` / `proc_run` / `switch_to`（`sched.c`、`proc.c`、`switch.S`，`LAB4 function3 2412953`） | 整体集成、`make grade` 评分与报告统稿 |

## 执行流程

`kern_init` 先用 Lab2 的 `page_init` 和 Best-Fit 分配器准备物理页，建立供内核使用的 Sv39 页表。接着登记 Lab3 的 Trap 入口，完成 VMA 自检，创建 `idleproc` 和 `initproc`。启动时正在执行的代码继续使用 `idleproc` 的栈和 PCB。进入 `cpu_idle` 后，调度器找到就绪的 `initproc`，切换过去执行。

## 三个模块

| 模块 | 实现 |
| --- | --- |
| 页映射 | `page_insert` 找到叶 PTE 后写入物理页号和权限。同页重新插入时只更新 PTE，换页时递增新页引用并在旧页引用归零后回收。页表更新后刷新 TLB。`page_remove` 清除已有映射，重复删除时直接返回。[pmm.c](../code/kern/mm/pmm.c) |
| 线程创建 | `alloc_proc` 初始化 PCB，`do_fork` 分配内核栈、准备现场、登记 PID 并将线程置为就绪。`copy_thread` 把初始 trapframe 放在栈顶，设置第一次切入时的 `ra` 和 `sp`。`copy_mm` 保留接口，本实验的内核线程共享同一张页表。[proc.c](../code/kern/process/proc.c) |
| 调度 | `schedule` 从当前线程的后继开始扫描就绪线程，并在需要时回到表头。`proc_run` 更新 `current`、写入 Sv39 `satp`、刷新 TLB，随后由 `switch_to` 保存旧线程和恢复新线程的 `ra`、`sp`、`s0–s11`。[sched.c](../code/kern/schedule/sched.c) · [switch.S](../code/kern/process/switch.S) |

第一次切到 `initproc` 时，`switch_to` 的 `ret` 根据预置的 `ra` 进入 `forkret`。随后 `forkrets` 把 `sp` 指向初始 trapframe，`__trapret` 恢复里面的寄存器，`sret` 根据 `sepc` 进入 `kernel_thread_entry`。入口把 `s1` 复制到 `a0` 作为参数，调用 `s0` 指向的 `init_main`。以后切回已经运行过的线程，会沿着它原来的调用栈从 `switch_to` 返回。

## 规格、提示词与调试

三个模块的前置条件、保证和可验证规格见[四段式提示词](prompt.md)。

| 实际发现 | 修复 |
| --- | --- |
| 初次构建时，骨架包含不存在的 `best_fit_pmm.h`，且 GCC 15.1 拒绝把 `__slob_free_pages` 的整数地址隐式传给 `kva2page`。 | 将已有 Best-Fit 实现接到骨架的 `default_pmm_manager`，使用对应头文件，并显式转换 SLOB 的内核虚拟地址类型。 |
| 第一次普通启动就显示页表自检通过，但核对代码时发现，循环把高半区地址截成有符号 `int`，实际跳过了直接映射检查。 | 启动后用已有映射辅助函数建立 4 KiB 直接映射，并用物理地址类型 `uintptr_t` 遍历检查，逐页确认 PTE 有效且目标物理地址一致。 |
| 第一次执行 `make grade` 时，测试线程声明为 `void (*)(void *)`，与 `kernel_thread` 要求的 `int (*)(void *)` 不兼容。 | 只修正测试回调的类型并标记其不会返回。测试中的调度步骤、断言和分值沿用原版。 |
| 中间页表的两次分配中，第二次失败时，原骨架会留下第一层新增页。 | 等两级分配都完成后再写入根页表项。若中途失败，先释放新页再返回 `-E_NO_MEM`。 |

## 扩展思考

1. `local_intr_save` 读取 `sstatus.SIE`，原先开启时清零并记住开启状态。`local_intr_restore` 根据保存值决定是否重新打开中断。嵌套调用中，内层看到的是已关中断的状态，因此内层退出时不会提前打开中断。它保护的是当前 hart 的临界区。
2. Sv32 使用两级页表，每级索引占 10 位。Sv39 为三级，Sv48 为四级，两者每级索引占 9 位。三种模式的常规页都是 4 KiB，页内偏移占 12 位。Sv39 的 `get_pte` 两段相似代码分别处理两个中间级，动作都是取索引、检查中间项、按需分配并清零下一级页表。
3. 当前接口用 `create` 同时支持查询和按需创建，调用简短，并能共享一套遍历逻辑。若后续要支持多种分页模式或大页，可以把共同的逐级遍历抽成内部函数，再用查询和创建两个接口表达不同的副作用。

## OS 原理对应

- 页表项规定虚拟页对应的物理页和权限，TLB 缓存地址翻译。更新 PTE 后执行 `sfence.vma` 可以使后续访问看到新的映射。页引用计数负责控制物理页何时能回到分配器。
- PCB 保存线程的状态与资源。函数调用边界的内核上下文保存 `ra`、`sp` 和被调用者保存寄存器。Trap 可在指令流中的任意位置发生，其 trapframe 保存更完整的寄存器现场及返回所需的 CSR 值。
- `need_resched` 与就绪状态驱动调度选择，寄存器切换使被选线程接着运行。本次实验展示按链表顺序进行的协作调度。用户地址空间复制、写时复制、按需调页、系统调用、抢占式时间片、多核同步和退出回收属于后续内容。

## 验证

环境为 WSL Ubuntu 22.04、RISC-V GCC 15.1.0、QEMU 4.1.1 和 OpenSBI v0.4。

- `make grade` 的 PMM、Process Create、Schedule 都通过，共 **30/30**。[评分日志](grade.log)
- 普通 `make qemu` 通过物理页、页表与 VMA 自检，随后 PID 为 1 的 `initproc` 输出 `Hello world!!`。线程函数返回后，骨架的 `do_exit` 打印 `process exit!!` 并进入内核监视器。[启动日志](qemu.log)
- 在临时副本中将空闲页减少到一页，向需要两级新页表的地址插入映射。实测返回 `-E_NO_MEM`，根页表项、可用页数和目标页引用计数均保持原值。

代码骨架来自课程站 [Lab4 官方下载](http://oslab.mobisys.top/lab2026/lab4.zip)。[实验要求](http://oslab.mobisys.top/lab2026/_book/lab4/lab4_2_1_exercises.html) · [报告要求](http://oslab.mobisys.top/lab2026/_book/lab4/lab4_5_labs_requirement.html)
