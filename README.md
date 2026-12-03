# Lab5 用户程序

默认镜像运行 `user/exit.c`。PID 2 创建子进程并等待它退出，父进程读回退出码。所有用户进程结束后，内核检查进程数量和可用内存，然后进入监视器。

- [实验报告](report/report.md) · [四段式提示词](report/prompt.md)
- [官方评分](report/grade.log) · [普通启动](report/qemu.log) · [写时复制验证](report/cowtest.log)
- [课程指导书](http://oslab.mobisys.top/lab2026/_book/lab5/lab5.html)

## 运行

在本机 WSL Ubuntu 22.04 中，从仓库根目录执行以下命令。

```bash
source /mnt/f/OS/.lab1-run/course-env.sh
cd code
make grade
make qemu
```

看到 `K>` 后按 `Ctrl+A`，松开后按 `X` 退出 QEMU。演示写时复制时运行 `make build-cowtest && make qemu`。切回默认程序时执行 `make clean && make qemu`。
