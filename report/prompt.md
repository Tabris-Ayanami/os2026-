# Lab5 模块规格与复现提示词

用户原始指令为“参照：[参照 Lab3 完成 Lab4] 完成lab5，也是新建一个lab5文件夹”。下列提示词按实际实现整理，供复现与核查使用。

## 一　用户态系统调用

```text
[PROMPT] 接通用户库、Trap 汇编、异常分发和 SYS_* 表。
[RELY] RV64 用户 ABI 使用 a0 保存编号，a1–a5 保存参数。当前 PCB 持有此次 trapframe。
[GUARANTEE] 有效调用返回结果，空槽和越界编号返回 -E_INVAL。嵌套内核异常可以继续使用内核栈。
[SPECIFICATION] 对 U-mode ecall 把 epc 加 4。sret 返回 U 态之前将内核栈顶写入 sscratch，返回 S 态时保持内核入口约定。用 SYS_putc 的寄存器和 GDB 单步检验。
```

## 二　装载和启动

```text
[PROMPT] 从 init_main 启动 user_main，加载 ELF，并让用户从其入口运行。
[RELY] 用户 ELF 已作为二进制数据链接进内核。mm_map 登记 VMA，pgdir_alloc_page 建立物理映射。
[GUARANTEE] 正确复制各段、清零 BSS、设置权限和用户栈。只有整个新地址空间构建成功才替换原映像。
[SPECIFICATION] 检查 ELF 头、段表、偏移和长度，入口必须位于可执行 VMA。内核线程预留栈顶 trapframe，设置 epc、sp、SPIE、SPP 后进 forkrets。测试坏映像可以返回错误，成功 exec 保持 PID。
```

## 三　进程复制与 COW

```text
[PROMPT] 实现 do_fork、copy_mm、dup_mmap、copy_range 和 COW 写故障处理。
[RELY] 父进程正在使用原地址空间，Page 保存物理页引用数，页表的 RSW 位可保存 COW 标志。本实验使用单 hart。
[GUARANTEE] 子进程得到独立内核栈和 trapframe，fork 在父进程返回子 PID，在子进程返回 0。普通 fork 的后续私有写入相互隔离。
[SPECIFICATION] 普通 fork 复制 VMA 和页表，原可写叶页的父子映射都清 W 并设 COW。原只读页保留权限。修改父 PTE 后使旧 TLB 翻译失效。写时先查 VMA、PTE 和引用数。多引用时分配并复制一页，单引用时恢复写权。内核向用户写回也要遵守此约定。失败时回收半成品。
```

## 四　退出、等待、让出和终止

```text
[PROMPT] 实现 do_wait、do_exit、do_yield、do_kill，核对孤儿收养与内存回收。
[RELY] PCB 通过 parent/cptr/optr/yptr 记录关系。WT_CHILD 可中断，调度器识别 need_resched。
[GUARANTEE] 父进程只回收自己的僵尸子进程，错误的退出码地址不会消费该子进程。退出时让 init 收养后代，保护 idle 和 init。
[SPECIFICATION] 在关中断的检查和入睡之间保持一致性，醒来重查条件。退出方先切回启动页表，再释放地址空间并记录退出码。等待方复制退出码后摘链、释放内核栈和 PCB。用 exit、badarg、spin、forktest 和 waitkill 覆盖不同路径。
```

## 调试与验证

```text
[PROMPT] 同时观察 QEMU 的宿主执行和客户机的 ecall/sret，并解释官方 divzero 的实测差异。
[RELY] 使用当前构建的 bin/kernel、obj/__user_exit.out 与 QEMU 4.1.1 的带符号宿主可执行文件。
[GUARANTEE] 地址来自反汇编，结论能追溯到双方调试日志。计分条件来自原版 grade.sh。
[SPECIFICATION] 客户机记录 syscall 编号、字符和返回 PC，宿主记录异常原因、目标地址和权限位。遇到 divzero 先查看生成的指令，再用明确的 RV64 除法操作验证 ISA 行为。
```
