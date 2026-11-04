# Lab3 提示词汇总（四段式）

2026-11-04 已根据测试脚本与实际复核结果修订以下规格：明确 Trapframe 栈帧布局与两级保存机制、`x2(sp)` 栈指针的延迟恢复顺序、新版 GCC 15.1 下 `sbadaddr` 寄存器编号映射、时钟中断 SBI 重新定时与 10 次统计阈值关机机制，以及区分 16 位与 32 位指令长度的 EPC 推进规则。
原始开发过程、分工核对及实际测试结果见 `report.md`。

> **开发背景与迭代说明**：
> 在初次迭代开发时，开发人员曾使用一条精简指令发起初始代码生成（“*先完成这个实验，注意要精简，一定要精简，不要防御性编程不要考虑太多，就只实现最基本的作业要求即可，主要要简明易懂方便我看*”）。Codex 依据骨架与 Lab2 基础代码生成后，在构建测试时遇到 GCC 15.1 汇编器报错 `Error: unknown CSR 'sbadaddr'`。经排查系 RISC-V 特权级规范演进导致助记符重命名，在汇编头部增加编号映射后顺利通过编译。随后团队严格遵照课程《AI驱动的操作系统实验》所倡导的**“四段式提示词”（PROMPT、RELY、GUARANTEE、SPECIFICATION）**工程规范，对本实验的模块需求、前置依赖、保证契约与测试 Case 进行了完整、严谨的反向形式化提炼与重构，形成了本份标准提示词复现文档。

本实验的模块划分如下：

| 编号 | 模块 | 涉及文件 | 负责人 |
|------|------|----------|--------|
| 1 | Trap 上下文恢复与 Trap 入口 | `kern/trap/trapentry.S` | 裴家昌 |
| 2 | 中断分发与时钟驱动处理 | `kern/trap/trap.c` | 裴家昌 |
| 3 | 异常分发与指令跳过处理 | `kern/trap/trap.c` | 王璞 |
| 4 | 工具链兼容与 CSR 映射修复 | `kern/trap/trapentry.S`、`libs/riscv.h` | 王璞 |
| 5 | 评分测试验证与自动化执行 | `tools/grade.sh`、`tools/test_lab3.c`、`kern/trap/trap.c` | 李易洲 |

---

## 一、Trap 上下文恢复与 Trap 入口功能（汇编底层）

````text
[PROMPT]
**任务**：修改 kern/trap/trapentry.S，实现 RESTORE_ALL 汇编宏以及 __alltraps 汇编入口函数，
建立汇编 Trap 处理底层与 C 语言 trap(struct trapframe *tf) 之间的调用闭环。使内核在发生中断或
异常时，能够完整保存处理器现场并安全传递给 C 处理函数；在 C 函数处理完成后，能够精确还原所有
通用寄存器及特权级控制状态，并通过 sret 正确返回被打断的代码执行流。

涉及文件：
- kern/trap/trapentry.S：实现 RESTORE_ALL 宏，补全 __alltraps 传参及 __trapret 返回流程；
- kern/trap/trap.h：提供 struct trapframe 和 struct pushregs 布局；
- kern/trap/trap.c：提供 C 语言 Trap 分发入口 void trap(struct trapframe *tf)。

**操作要求**：你必须在项目中修改实际文件，而不是只展示代码片段。只补全标有 
“#lab3 function1 <学号>” 的位置。严格与已有宏 SAVE_ALL 保持栈帧布局对应。
特别注意 x2 (sp) 必须在所有依赖当前栈的寄存器恢复完成后才能最后恢复，不得破坏栈寻址。
不得修改 trap.h 中的结构体定义，不得破坏 RISC-V 函数调用约定。

**输出要求**：直接进行文件操作。遵循下面 [RELY]、[GUARANTEE]、[SPECIFICATION] 中的要求，
保证代码在 RV64 架构下无警告、无编译错误。

[RELY]
// 汇编宏与常量（kern/trap/trapentry.S、libs/riscv.h）
#define REGBYTES 8                 // 64 位系统每个寄存器占用 8 字节
#define STORE sd                    // 64 位字长存储指令
#define LOAD ld                     // 64 位字长加载指令

// 栈帧结构（kern/trap/trap.h）
struct pushregs {
    uintptr_t zero;  // 0*REGBYTES
    uintptr_t ra;    // 1*REGBYTES
    uintptr_t sp;    // 2*REGBYTES (原始被打断执行流的 sp)
    uintptr_t gp;    // 3*REGBYTES
    uintptr_t tp;    // 4*REGBYTES
    uintptr_t t0;    // 5*REGBYTES
    uintptr_t t1;    // 6*REGBYTES
    uintptr_t t2;    // 7*REGBYTES
    uintptr_t s0;    // 8*REGBYTES
    uintptr_t s1;    // 9*REGBYTES
    uintptr_t a0;    // 10*REGBYTES
    uintptr_t a1;    // 11*REGBYTES
    uintptr_t a2;    // 12*REGBYTES
    uintptr_t a3;    // 13*REGBYTES
    uintptr_t a4;    // 14*REGBYTES
    uintptr_t a5;    // 15*REGBYTES
    uintptr_t a6;    // 16*REGBYTES
    uintptr_t a7;    // 17*REGBYTES
    uintptr_t s2;    // 18*REGBYTES
    uintptr_t s3;    // 19*REGBYTES
    uintptr_t s4;    // 20*REGBYTES
    uintptr_t s5;    // 21*REGBYTES
    uintptr_t s6;    // 22*REGBYTES
    uintptr_t s7;    // 23*REGBYTES
    uintptr_t s8;    // 24*REGBYTES
    uintptr_t s9;    // 25*REGBYTES
    uintptr_t s10;   // 26*REGBYTES
    uintptr_t s11;   // 27*REGBYTES
    uintptr_t t3;    // 28*REGBYTES
    uintptr_t t4;    // 29*REGBYTES
    uintptr_t t5;    // 30*REGBYTES
    uintptr_t t6;    // 31*REGBYTES
};

struct trapframe {
    struct pushregs gpr; // 32 个槽位 (0..31)
    uintptr_t status;    // 32*REGBYTES: sstatus CSR
    uintptr_t epc;       // 33*REGBYTES: sepc CSR
    uintptr_t badvaddr;  // 34*REGBYTES: sbadaddr / stval CSR
    uintptr_t cause;     // 35*REGBYTES: scause CSR
}; // 总大小为 36 * REGBYTES

// 已有的 SAVE_ALL 行为：
// 1. csrw sscratch, sp (暂存当前栈指针)
// 2. addi sp, sp, -36 * REGBYTES (在当前栈上开辟 288 字节的 trapframe)
// 3. 依次 STORE x0, x1, x3..x31 到 0..31 槽位
// 4. csrrw s0, sscratch, x0 (原子读出原 sp 并将 sscratch 置 0，指示已处于内核态)
// 5. 将 s0(原 sp) 存入 2*REGBYTES(sp)；
// 6. 依次读取 sstatus, sepc, sbadaddr, scause 并存入 32..35*REGBYTES(sp)。

// C 语言调用接口
void trap(struct trapframe *tf);

[GUARANTEE]
必须实现或修改的汇编段：
```assembly
    .macro RESTORE_ALL
    # 从 36 * REGBYTES 的 trapframe 中恢复 CSR 与通用寄存器
    .endm

    .globl __alltraps
    .align(2)
__alltraps:
    SAVE_ALL
    # 按照 RISC-V ABI 传递 trapframe 地址给 trap(tf) 并调用
    call trap

    .globl __trapret
__trapret:
    RESTORE_ALL
    sret
```

不得修改：
- SAVE_ALL 的保存顺序与槽位分配；
- struct trapframe 的内存布局；
- trap() 的函数签名；
- 不得在恢复通用寄存器完成前提前覆盖 sp 寄存器。

[SPECIFICATION]
## __alltraps 入口与传参

**Pre-Condition**：
- 发生中断或异常，CPU 硬件已自动完成：
  - 将当前 PC 存入 `sepc`；
  - 将产生 Trap 的原因存入 `scause`；
  - 将发生故障的虚拟地址或非法指令编码写入 `stval/sbadaddr`；
  - 将 `sstatus.SIE` 保存到 `sstatus.SPIE`，并将 `sstatus.SIE` 置 0（关中断）；
  - 将当前特权级（U 态或 S 态）记录在 `sstatus.SPP` 中；
  - 跳转至 `stvec` 寄存器指向的地址，即 `__alltraps`。
- `SAVE_ALL` 宏执行完毕，内核栈上已成功压入完整的 `struct trapframe`，当前 `sp` 寄存器正指向该栈帧基址。

**Post-Condition**：
- 寄存器 `a0` 存放当前 `struct trapframe` 的基地址（即当前 `sp` 的值）；
- 成功跳转至 C 语言函数 `trap(tf)`；
- 遵循 RISC-V 调用约定，内核寄存器未被非预期破坏。

**Case 1（正常进入与传参）**：
- 行为：执行 `mv a0, sp`，紧接着执行 `call trap`。
- 结果：C 语言的 `trap` 函数接收到底层压栈生成的 `tf` 指针并开始分发。

## RESTORE_ALL 栈帧恢复

**Pre-Condition**：
- `trap(tf)` 执行完毕并正常返回；
- 程序流进入 `__trapret`；
- 当前 `sp` 依然严格指向 36 个槽位构成的 `struct trapframe`。

**Post-Condition**：
- `sstatus` CSR 恢复为 32*REGBYTES(sp) 中保存的数值；
- `sepc` CSR 恢复为 33*REGBYTES(sp) 中保存的数值（该值可能已被异常处理函数更新过）；
- 通用寄存器 `x1(ra)`、`x3(gp)..x31(t6)` 全部精确恢复为 Trap 发生前的原始值；
- 栈指针寄存器 `x2(sp)` 最终恢复为 2*REGBYTES(sp) 中保存的原执行流栈指针；
- 在执行 `sret` 前，所有通用寄存器与特权状态均已还原就绪。

**Case 1（CSR 寄存器恢复）**：
- 行为：先使用临时寄存器（如 `t0`）通过 `LOAD t0, 32*REGBYTES(sp)` 加载并 `csrw sstatus, t0`；再通过 `LOAD t0, 33*REGBYTES(sp)` 加载并 `csrw sepc, t0`。
- 结果：特权级控制状态和返回地址正确载入硬件 CSR。由于此时 `t0` 随后仍会被覆盖恢复，临时借用不会破坏上下文。

**Case 2（通用寄存器恢复）**：
- 行为：利用 `.irp n, 1, 3, 4, ..., 31` 宏展开指令，依次执行 `LOAD x\n, \n*REGBYTES(sp)`。
- 结果：恢复除 `x0`（恒零无需恢复）和 `x2(sp)` 外的所有 30 个通用寄存器。

**Case 3（栈指针 x2(sp) 延迟恢复）**：
- 条件：所有其他寄存器（包括 `t0-t6`、`s0-s11` 等）已完全加载完毕。
- 行为：最后一条加载指令执行 `LOAD sp, 2*REGBYTES(sp)`。
- 结果：若提前恢复 `sp`，则后续基于 `sp` 的相对寻址将完全错乱并破坏内存数据；延迟至最后恢复可保证寻址基准稳定，并在恢复完毕的瞬间无缝切换回被打断程序的栈。

## __trapret 异常返回

**Pre-Condition**：
- `RESTORE_ALL` 已执行完毕。

**Post-Condition**：
- 执行 `sret` 指令，硬件原子执行：
  - 将特权级设置为 `sstatus.SPP` 记录的模式；
  - 将 `sstatus.SIE` 恢复为 `sstatus.SPIE` 的值；
  - 将 `sstatus.SPIE` 置 1，`sstatus.SPP` 置 0；
  - 将 PC 设置为 `sepc` 的值并恢复执行。

**Requirements**：
- 汇编代码必须按 4 字节对齐（`.align 2`）；
- 必须严格保留现场，在断点异常测试（`GRADE_LAB3_CONTEXT`）中，32 个寄存器的恢复比对必须 100% 吻合（返回码为 0）。
````

---

## 二、中断处理功能（时钟驱动、周期统计与关机）

````text
[PROMPT]
**任务**：修改 kern/trap/trap.c，实现 void interrupt_handler(struct trapframe *tf) 函数。
能够从 trapframe 的 cause 字段中正确剔除中断标志位，对不同类型的中断进行分类处理：
对 Supervisor 模式时钟中断（IRQ_S_TIMER），必须重新预约下一次时钟事件，累加 ticks 计数器，
每满 100 次输出一次统计信息，并在累计达到 10 次统计（1000 次 ticks）后安全关机；
对 Supervisor 软件中断与外部中断，输出对应提示信息；
对未支持的中断类型，输出未知警告并通过 print_trapframe(tf) 打印现场以供调试。

涉及文件：
- kern/trap/trap.c：实现 interrupt_handler(tf)；
- kern/driver/clock.h、clock.c：提供 clock_set_next_event() 及 ticks 全局变量；
- libs/sbi.h：提供 sbi_shutdown() 系统关机接口；
- libs/riscv.h：提供 IRQ_S_TIMER、IRQ_S_SOFT、IRQ_S_EXT 常量。

**操作要求**：修改实际文件中的 interrupt_handler 函数。保留已有的 print_ticks() 函数，
确保计数与打印格式与评分脚本要求严格一致。不要修改已有的时钟驱动参数。

**输出要求**：直接进行文件修改。遵循下面 [RELY]、[GUARANTEE]、[SPECIFICATION] 规范。

[RELY]
// 常量与全局变量（kern/trap/trap.c、libs/riscv.h）
#define TICK_NUM 100            // 每 100 次中断输出一次统计
#define SHUTDOWN_AFTER 10       // 输出 10 次统计后系统自动关机
extern volatile size_t ticks;   // 时钟中断计数器

// 中断编号定义（libs/riscv.h）
#define IRQ_S_SOFT   1          // Supervisor 软件中断
#define IRQ_S_TIMER  5          // Supervisor 定时器中断
#define IRQ_S_EXT    9          // Supervisor 外部中断

// 可用接口（libs/sbi.h、kern/driver/clock.h、kern/trap/trap.h）
void clock_set_next_event(void); // 调用 sbi_set_timer() 重新预约时钟比较器
void sbi_shutdown(void);         // 向 OpenSBI 发起系统关机请求
static void print_ticks(void);   // 输出 "%d ticks\n" (TICK_NUM)
void print_trapframe(struct trapframe *tf);
void cprintf(const char *fmt, ...);

[GUARANTEE]
必须实现或修改的接口：
```c
void interrupt_handler(struct trapframe *tf);
```

不得改变函数原型，不得重命名或移除全局计数器 ticks。

[SPECIFICATION]
## interrupt_handler

**Pre-Condition**：
- `tf != NULL` 且指向当前栈帧；
- `(intptr_t)tf->cause < 0`，即 `scause` 寄存器最高位（Interrupt 位，bit 63）为 1。

**Post-Condition**：
- 通过位掩码 `tf->cause & ~(1UL << 63)` 提取出的纯中断编号得到正确分发；
- 对于 `IRQ_S_TIMER`：
  - 调用 `clock_set_next_event()` 成功更新 OpenSBI 下一次定时中断比较点；
  - `ticks` 严格自增 1；
  - 若 `ticks % TICK_NUM == 0`，调用 `print_ticks()` 向控制台输出统计行；
  - 若 `ticks == TICK_NUM * SHUTDOWN_AFTER`，调用 `sbi_shutdown()` 安全退出 QEMU；
- 对于 `IRQ_S_SOFT`：控制台输出 `"Supervisor software interrupt\n"`；
- 对于 `IRQ_S_EXT`：控制台输出 `"Supervisor external interrupt\n"`；
- 对于其余未知中断编号：控制台输出 `"Unknown interrupt: cause %llu\n"` 并调用 `print_trapframe(tf)`。

**Case 1（时钟中断持续触发）**：
- 条件：`cause == IRQ_S_TIMER`。
- 行为：必须在处理逻辑中首先调用 `clock_set_next_event()`，随后执行 `ticks++`。
- 结果：定时器中断可持续、周期性发生；若漏掉重新设置，系统将仅响应一次时钟中断便永久停滞。

**Case 2（周期统计到达 100 ticks）**：
- 条件：`ticks % 100 == 0`。
- 行为：触发 `print_ticks()`，输出形如 `"100 ticks"`。在普通内核启动及测试用例 3 中用于验证中断持续性。

**Case 3（累计达到关机阈值）**：
- 条件：`ticks == 1000`（即 10 次 100 ticks）。
- 行为：调用 `sbi_shutdown()`。
- 结果：系统自动干净退出，避免在 headless 测试或批处理评测时由于无休止的内核死循环导致评测挂起超时。

**Case 4（未识别的中断）**：
- 条件：中断编号非 1、5、9。
- 行为：格式化打印未知编号，并输出当前寄存器现场快照，保证系统具备可观测性。

**Requirements**：
- 必须正确去除最高位掩码，保证 switch-case 匹配的是无符号正整数；
- 严禁在时钟中断中漏掉 `clock_set_next_event()` 调用。
````

---

## 三、异常处理功能（指令跳过与异常打印）

````text
[PROMPT]
**任务**：修改 kern/trap/trap.c，实现 void exception_handler(struct trapframe *tf) 函数。
对系统运行过程中产生的同步异常进行精确分发：对非法指令异常（CAUSE_ILLEGAL_INSTRUCTION）
和断点异常（CAUSE_BREAKPOINT），输出指示信息，并依据引发异常的指令自身长度（识别 16 位压缩指令
与 32 位标准指令）正确推进 tf->epc，避免发生返回后死循环重复触发同一异常；对未定义或未支持的异常，
打印完整 trapframe 现场并直接返回。

涉及文件：
- kern/trap/trap.c：实现 exception_handler(tf) 及 trap_dispatch(tf)；
- libs/riscv.h：提供 CAUSE_ILLEGAL_INSTRUCTION (0x2) 与 CAUSE_BREAKPOINT (0x3) 常量；
- kern/trap/trap.h：提供 print_trapframe(tf)。

**操作要求**：修改实际文件中的 exception_handler 函数。只在标有
“#lab3 function2 <学号>” 的代码块内填入实现。特别注意推进 tf->epc 时，必须基于指令的实际长度，
不能简单硬编码为固定值 4（因为 RISC-V 包含 2 字节压缩指令）。

**输出要求**：直接进行代码修改。遵循下面 [RELY]、[GUARANTEE]、[SPECIFICATION] 规范。

[RELY]
// 异常编号定义（libs/riscv.h）
#define CAUSE_ILLEGAL_INSTRUCTION 0x2 // 非法指令异常
#define CAUSE_BREAKPOINT          0x3 // 断点异常 (ebreak)

// 可用函数
void print_trapframe(struct trapframe *tf);
void cprintf(const char *fmt, ...);

// RISC-V 变长指令长度识别规则：
// 读取 tf->epc 处前 16 位无符号整数 instruction：
// 若 (instruction & 0x3) == 0x3，表明是标准的 32 位（4 字节）指令；
// 否则（低 2 位为 00、01 或 10），表明是 16 位（2 字节）压缩指令 (RVC)。

[GUARANTEE]
必须实现或修改的接口：
```c
void exception_handler(struct trapframe *tf);
```

不得改变函数原型。必须且仅针对已知并需恢复的异常推进 `tf->epc`，兜底异常不得盲目推进 `epc`。

[SPECIFICATION]
## exception_handler

**Pre-Condition**：
- `tf != NULL` 且指向保存完备的 `trapframe`；
- `(intptr_t)tf->cause >= 0`，即最高位为 0（代表同步异常）。

**Post-Condition**：
- 若为 `CAUSE_ILLEGAL_INSTRUCTION`：
  - 打印 `"Illegal instruction at 0x%llx\n", tf->epc`；
  - 根据指令长度，`tf->epc` 相应增加 2 字节或 4 字节；
- 若为 `CAUSE_BREAKPOINT`：
  - 打印 `"Breakpoint at 0x%llx\n", tf->epc`；
  - 根据指令长度，`tf->epc` 相应增加 2 字节或 4 字节；
- 若为未处理异常：
  - 调用 `print_trapframe(tf)` 打印现场，直接返回，不修改 `tf->epc`。

**Case 1（非法指令异常 - 32 位指令）**：
- 条件：`tf->cause == CAUSE_ILLEGAL_INSTRUCTION`，且 `(*(uint16_t *)tf->epc & 3) == 3`。
- 行为：输出提示信息，`tf->epc += 4`。
- 结果：异常返回后 CPU 执行该非法指令之后的下一条指令，测试用例 2 顺利通过。

**Case 2（断点异常 - 16 位压缩指令或标准指令）**：
- 条件：`tf->cause == CAUSE_BREAKPOINT`。
- 行为：输出提示信息；通过读取 `*(uint16_t *)tf->epc` 判断低两位，若为标准指令则 `+4`，若为压缩指令（例如 `c.ebreak`）则 `+2`。
- 结果：从断点指令正常跳过，返回到断点下一条指令继续执行，测试用例 1 顺利完成。

**Case 3（未知异常兜底）**：
- 条件：`tf->cause` 为其他未显式处理的异常号。
- 行为：打印 `print_trapframe(tf)` 并保留 `tf->epc` 不变，防止因盲目跳转引发不可预知的二级内核故障。

**Requirements**：
- 读取 `tf->epc` 指向的内存时，应以 16 位指针 `(uint16_t *)` 进行解引用，以安全支持 2 字节对齐的压缩指令；
- 代码必须通过 `-Wall -Werror` 编译。
````

---

## 四、工具链兼容与 CSR 映射修复（调试排错专节）

````text
[PROMPT]
**任务**：排查并修复在 GCC 15.1 / binutils 2.40+ 现代工具链下，编译 kern/trap/trapentry.S 时出现的
`Error: unknown CSR 'sbadaddr'` 错误。在不修改基础框架头文件的前提下，通过编号宏映射使得原有汇编
宏能够透明兼容最新特权级架构规范。

涉及文件：
- kern/trap/trapentry.S：汇编宏定义源文件；
- libs/riscv.h：提供 CSR 编号定义（CSR_SBADADDR 为 0x143）。

**操作要求**：查阅 RISC-V 规范与 libs/riscv.h，利用已有常数进行预处理映射，使 SAVE_ALL 中原有的
`csrr s3, sbadaddr` 指令能够顺利汇编，不破坏后续的 RESTORE_ALL 结构。

**输出要求**：直接修改 kern/trap/trapentry.S，提供可重现的修复方案。

[RELY]
// libs/riscv.h 中已有的 CSR 编号常量：
#define CSR_SBADADDR 0x143

// 背景知识：
// 在 RISC-V 特权级规范 v1.9 中，存放故障地址的 CSR 名为 sbadaddr；
// 从 RISC-V 特权级规范 v1.10 起，该寄存器更名为 stval (Supervisor Trap Value)；
// GCC 15.1 配套的 GNU as 移除了对旧助记符 sbadaddr 的字符串识别，但硬件编码 0x143 始终未变。

[GUARANTEE]
必须保证：
- 汇编器在解析 `sbadaddr` 时能直接展开为 `CSR_SBADADDR` (即立即数 `0x143`)；
- 不修改 `libs/riscv.h` 等全局框架文件。

[SPECIFICATION]
## sbadaddr 兼容映射

**Pre-Condition**：
- 使用新版 riscv64-unknown-elf-as 汇编 `csrr s3, sbadaddr` 会报告语法错误。

**Post-Condition**：
- 在 `kern/trap/trapentry.S` 头部包含 `#include <riscv.h>` 之后，添加：
  ```assembly
  #define sbadaddr CSR_SBADADDR  /* 新版汇编器按编号读取 stval */
  ```
- 汇编器成功将指令编码为对 CSR 0x143 的读取，保持与 ucore 现有代码的二进制兼容性。

**Requirements**：
- 映射必须位于使用该助记符的宏（SAVE_ALL）之前。
````

---

## 五、实验演进与分支任务的辅助提问

本节记录在 Lab3 开发、代码实现与原理探究过程中，团队成员与 AI 助手之间开展的深度技术研讨与辅助提问，涵盖架构规范、指令编码、调用约定及测试评测要点。

````text
[Q1: 关于 Trap 上下文保存顺序与栈指针恢复的底层原理]
问题：
在 kern/trap/trapentry.S 的 SAVE_ALL 中，我们可以看到 x2(sp) 被暂存在 sscratch，随后存入 2*REGBYTES(sp)；而在 RESTORE_ALL 时，为什么必须把 LOAD sp, 2*REGBYTES(sp) 放在所有寄存器恢复的最后一步？如果把它提前到中间（比如按 x1..x31 的自然顺序恢复），会导致什么后果？

AI 解答要点：
1. 寻址依赖性：在 RESTORE_ALL 执行期间，代码必须通过类似 `LOAD x10, 10*REGBYTES(sp)` 的基址加偏移寻址方式从内核栈中加载数据。此时通用寄存器 sp 扮演着“数据源指针”的关键角色。
2. 状态破坏链：如果提前执行了 `LOAD sp, 2*REGBYTES(sp)`，sp 寄存器瞬间被改写为 Trap 发生前原执行流的栈指针（例如用户栈或外部嵌套栈）。一旦 sp 被改变，后续的所有 `LOAD xN, N*REGBYTES(sp)` 将完全基于错误的目标地址进行解引用，不仅无法恢复原寄存器数据，还可能引发非法地址访存异常（Fault Load），导致内核崩溃（Panic）。
3. 结论：在没有额外临时基址寄存器可用的情况下，栈指针必须是离开栈帧前的最后一道恢复动作，恢复完成后紧接着就是 sret。
````

````text
[Q2: 关于 RISC-V 变长指令长度识别与 EPC 推进机制]
问题：
在 exception_handler() 中，为了跳过触发断点（ebreak）或非法指令的语句，代码通过 `*(uint16_t *)tf->epc` 提取指令，并采用 `(instruction & 3) == 3 ? 4 : 2` 计算步长。请解释 RISC-V 指令集规范中如何从指令低位编码区分标准 32 位指令与 RVC（16 位压缩指令），以及为什么不能简单把指针强转为 `uint32_t *` 读取？

AI 解答要点：
1. RISC-V 编码规范（Base Instruction Length Encoding）：
   - RISC-V 支持扩展至任意变长指令，其长度信息严格编码在指令的首个 16 位字的低有效位中；
   - 若最低两位 [1:0] 为 `11`（即 `& 3 == 3`），则该指令长度至少为 32 位（本实验所涉及的标准整数指令均为 32 位）；
   - 若最低两位 [1:0] 为 `00`、`01` 或 `10`，则该指令为 16 位的 RVC（Compressed）压缩指令（如 `c.ebreak`、`c.add` 等）。
2. 指针强转为 uint16_t* 的安全考量：
   - 如果发生异常的指令本身是一条位于页末边界或跨对齐边界的 16 位指令，强制以 32 位（`uint32_t *`）解引用可能触发对未映射内存的非法访存；
   - 此外，在 RV64C 开启时，指令仅要求 2 字节（16 位）对齐，以 16 位读取可完全规避对齐惩罚。
````

````text
[Q3: 关于 RISC-V 特权级切换与 sret 硬件自动化动作]
问题：
从中断处理返回时，操作系统只执行了一条 `sret` 汇编指令。请说明 RISC-V CPU 在执行 sret 时，硬件内部在无需软件干预的情况下自动执行了哪些原子操作？这些操作是如何保证中断使能状态恢复和特权级切换的？

AI 解答要点：
1. 程序计数器 PC 切换：CPU 自动把当前 PC 设置为 `sepc` 寄存器中的值，从而返回到发生中断的下一条指令或异常处理推进后的新指令处。
2. 特权级还原：CPU 将当前处理器的特权级恢复为 `sstatus.SPP`（Supervisor Previous Privilege）中所记录的特权级（0 代表 U 态，1 代表 S 态）。同时硬件将 `sstatus.SPP` 清零。
3. 中断开关状态（Interrupt Enable）恢复：CPU 将 `sstatus.SIE`（Supervisor Interrupt Enable）设置为当前 `sstatus.SPIE`（Supervisor Previous Interrupt Enable）的值，从而还原 Trap 进入前的开中断/关中断状态。随后硬件将 `sstatus.SPIE` 强制置为 1。
4. 这种硬件协同设计保证了“返回执行流”、“恢复中断使能”与“降回目标特权级”以原子方式瞬间生效，消除了特权级与状态不匹配的脆弱时间窗口。
````

````text
[Q4: 关于 CSR 规范演进与 sbadaddr 兼容性排错]
问题：
为什么在低版本指导书或旧教材中，CSR 寄存器通常被称为 `sbadaddr`，而在现代 GCC 工具链下却报语法错误？libs/riscv.h 中是如何定义这些宏的？

AI 解答要点：
1. 规范历史沿革：在早期的 RISC-V Privileged Architecture v1.9 中，用于记录触发异常的地址的 CSR 命名为 `sbadaddr`（Supervisor Bad Address）。但在 v1.10 及之后的正式规范中，RISC-V 委员会认为该寄存器不仅用于记录地址（如访存异常），在遇到非法指令异常时还会存放指令的原始编码值，因此更名为语义更为宽泛的 `stval`（Supervisor Trap Value）。
2. 工具链行为：GCC 15.1 默认启用最新 Privileged Spec（通常为 v1.12 或更高），其内置汇编助记符表中已废弃并移除了 `sbadaddr` 字符串。
3. 兼容方案：无论是 `sbadaddr` 还是 `stval`，其底层的 12 位 CSR 地址始终固定为 `0x143`。在 `libs/riscv.h` 中已经包含 `#define CSR_SBADADDR 0x143`，通过预处理宏 `#define sbadaddr CSR_SBADADDR`，汇编器即可将助记符替换为 CSR 编号常量，从而完美规避名称废弃问题。
````

````text
[Q5: 关于 OpenSBI 时钟中断的重填机制与评测流程]
问题：
为什么时钟中断在每次进入 interrupt_handler 时，都必须显式调用 `clock_set_next_event()`？它与经典 x86 架构上的 8253/APIC 定时器有何机制上的不同？

AI 解答要点：
1. 硬件定时器机制差异：
   - 经典 x86 的 8253 计数器具有周期性自动重装载（Auto-reload）模式，一旦设定计数值，硬件内部会自动循环倒计时并触发中断；
   - RISC-V 采用了更为精简的比较器机制（`mtime` 与 `mtimecmp`）。硬件维护一个单调递增的 64 位全局计时器 `mtime`，当且仅当 `mtime >= mtimecmp` 时拉高时钟中断信号。硬件自身**不会**自动递增 `mtimecmp`。
2. 软件重填职责：S 态操作系统必须通过 SBI 接口（`sbi_set_timer`）显式请求固件将 `mtimecmp` 设置为未来的某个计数值（`get_cycles() + timebase`），这相当于清除当前中断挂起并预约下一次事件。若未调用，`mtime` 将始终大于旧的比较值，导致中断无法再次产生有效沿触发，或者产生持续的假中断风暴。
3. 测试用例 3（GRADE_LAB3_TIMER）正是通过要求持续达到 200 ticks，全面检验了内核是否正确维护了这条时钟重填闭环。
````
