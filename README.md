# xv6-scheduler
## Implementing and benchmarking CPU scheduling algorithms in the xv6 operating system.


### Environment Setup

The implementation is intended to run on Ubuntu using the RISC-V cross-compilation toolchain and QEMU emulator. The required dependencies can be installed using the following commands:

```bash
sudo apt update
sudo apt install build-essential gcc-riscv64-linux-gnu \
binutils-riscv64-linux-gnu qemu-system-misc gdb-multiarch \
git perl bc
```

QEMU version 7.2 or later is required by the provided Makefile.

All commands should be executed from the root directory of the xv6 repository.

### Compiling and Running FIFO

To compile xv6 with the FIFO scheduling algorithm, execute:

```bash
make clean
make qemu SCHEDULER=FIFO CPUS=1
```

Once xv6 has finished booting, execute the following command inside the xv6 shell:

```bash
fifotest
```

The test creates three child processes with different CPU burst lengths and evaluates whether they complete in their ready-queue insertion order. The program displays scheduling statistics, expected and actual completion orders, and a PASS or FAIL result.

### Compiling and Running SJF

Exit QEMU by pressing Ctrl+A followed by X. Then execute:

```bash
make clean
make qemu SCHEDULER=SJF CPUS=1
```

Once xv6 has finished booting, execute:

```bash
sjftest
```

The test creates the same three workloads but assigns estimated CPU burst lengths using the `setburst()` system call. The expected completion order is from the shortest estimated burst to the longest.

### Compiling and Running CFS

The existing CFS implementation remains available for comparison:

```bash
make clean
make qemu SCHEDULER=CFS CPUS=1
```

Inside the xv6 shell, execute:

```bash
cfstest
```

CFS remains the default scheduling algorithm when no scheduler is explicitly specified.

### Testing Conditions

All scheduling experiments should be conducted using a single CPU to ensure that processes execute sequentially and that their completion order can be evaluated consistently. The `make clean` command must be executed before switching scheduling algorithms because scheduler selection occurs at compile time.

No source-code modifications should be necessary when switching between the three scheduling algorithms after the integration files have been installed.

