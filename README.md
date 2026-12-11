# FOS Kernel Project

An educational operating-system kernel project based on the FOS framework. It provides a command-line kernel environment for exploring operating-system internals, including memory management, paging, CPU scheduling, process management, and inter-process communication.

## Table of Contents

- [Project Overview](#project-overview)
- [Implemented Components](#implemented-components)
- [Project Structure](#project-structure)
- [Requirements](#requirements)
- [Download the Project](#download-the-project)
- [Build and Run](#build-and-run)
- [Testing the Kernel](#testing-the-kernel)
- [Useful Kernel Commands](#useful-kernel-commands)
- [Troubleshooting](#troubleshooting)
- [Team Workflow](#team-workflow)

## Project Overview

FOS boots as a small operating-system kernel and provides a `FOS>` command prompt. From this prompt, users can inspect kernel information, manage and run user environments, change scheduling and page-replacement policies, and execute built-in tests.

## Implemented Components

### 1. Kernel Memory Management

- Kernel heap allocation and deallocation using `kmalloc()` and `kfree()`.
- Dynamic buddy allocation for small allocations.
- Page-based allocation for larger allocations.
- Physical-to-virtual and virtual-to-physical address translation for kernel heap pages.
- Kernel heap resizing using `krealloc()`.

### 2. User Memory Management

- User heap allocation and deallocation using `malloc()` and `free()`.
- Shared-memory operations using `smalloc()`, `sget()`, and `sfree()`.
- Page allocation and mapping integrated with paging and fault-handling mechanisms.

### 3. CPU Scheduling

- Round-Robin (RR) scheduling.
- Multi-Level Feedback Queue (MLFQ) scheduling.
- Configurable MLFQ queue count, time quantums, and starvation threshold.
- Priority-based scheduling support and related test cases.

### 4. Paging and Page Replacement

- Page-fault handling and working-set management.
- FIFO page placement and replacement.
- LRU working-set management using active and second-level lists.
- Page buffering and configurable page-replacement policies.

### 5. Inter-Process Communication (IPC)

- Mailbox creation and deletion.
- Connecting to and disconnecting from mailboxes.
- Sending, receiving, and broadcasting messages.

### 6. Kernel Services and Utilities

- Environment and process management.
- System-call handling.
- Exception and page-fault handling.
- Kernel command prompt and built-in test commands.

## Project Structure

```text
FOS-Kernel-Project/
├── boot/          # Boot and initialization code
├── inc/           # Shared headers and system definitions
├── kern/          # Kernel implementation
│   ├── cmd/       # Kernel command prompt and commands
│   ├── conc/      # Synchronization and concurrency
│   ├── cpu/       # CPU initialization and scheduling
│   ├── ipc/       # Inter-process communication
│   ├── mem/       # Kernel memory management
│   ├── proc/      # Process and environment management
│   ├── tests/     # Built-in kernel tests
│   └── trap/      # Interrupts, exceptions, and fault handling
├── lib/           # Shared library code
├── user/          # User programs loaded by the kernel
├── GNUmakefile    # Build configuration
├── .bochsrc       # Bochs emulator configuration
└── README.md
```

## Requirements

The build configuration in this repository targets 32-bit x86 and expects the following tools to be installed and available in your environment:

- **GNU Make** (`make`)
- **i386-elf GCC toolchain** (`i386-elf-gcc`, `i386-elf-as`, `i386-elf-ld`, `i386-elf-objcopy`, `i386-elf-objdump`, and related binutils)
- **Perl** (used by the build scripts)
- **Bochs** (to run the generated disk image)
- A Unix-like build environment with utilities such as `dd` (Linux or WSL is recommended for Windows users)

> **Important:** The `GNUmakefile` invokes the `i386-elf-*` compiler and binutils commands directly. Make sure those commands are on your `PATH` before building. Installing a regular native GCC compiler alone is not sufficient unless it provides the required 32-bit x86 ELF toolchain commands.

## Download the Project

### Option 1: Clone with Git

```bash
git clone https://github.com/mariamayman815/FOS-Kernel-Project.git
cd FOS-Kernel-Project
```

### Option 2: Download ZIP from GitHub

1. Open the project's GitHub repository.
2. Click **Code**.
3. Select **Download ZIP**.
4. Extract the ZIP archive.
5. Open a terminal in the extracted project root (the directory containing `GNUmakefile`).

## Build and Run

Run all commands below from the project root directory.

### 1. Check that the required tools are available

```bash
make --version
i386-elf-gcc --version
bochs --version
perl --version
```

If a command is not found, install the corresponding tool or add its installation directory to your `PATH` before continuing.

### 2. Build the kernel and disk image

```bash
make clean
make
```

- `make clean` removes the generated `obj/` build directory.
- `make` compiles the kernel and user programs and creates `obj/kern/bochs.img`.

A clean build is recommended after changing shared header files because the supplied makefile notes limitations in its incremental dependency handling.

### 3. Run FOS in Bochs

```bash
make bochs
```

This target builds the disk image if necessary and launches Bochs using the repository's `.bochsrc` configuration. The configuration expects the generated image at `obj/kern/bochs.img` and uses the BIOS/VGA BIOS files included in the project.

When the kernel finishes booting, the `FOS>` prompt should be available. Type `help` to display the commands supported by the running kernel.

### 4. Clean generated files

```bash
make clean
```

To remove the build output and the additional Bochs log/output files:

```bash
make realclean
```

## Testing the Kernel

Tests are run from the `FOS>` prompt, not from the operating-system terminal. The test dispatcher is implemented in `kern/tests/tst_handler.c`.

### Kernel heap tests

The kernel heap test command accepts a placement strategy and a test operation:

```text
tst kheap <strategy> <operation> [allocator]
```

Supported strategies in the test handler:

- `FF` — First Fit
- `BF` — Best Fit
- `NF` — Next Fit
- `WF` — Worst Fit
- `CF` — Custom Fit

Examples:

```text
tst kheap CF kmalloc blk
tst kheap CF kfree page
tst kheap CF kvirtaddr
tst kheap CF kphysaddr
tst kheap CF krealloc both
```

For `kmalloc`, `kfree`, and `krealloc`, the allocator argument can be `blk`, `page`, or `both`. The `kvirtaddr` and `kphysaddr` operations do not take an allocator argument.

### Dynamic allocator tests

```text
tst dynalloc init
tst dynalloc alloc
tst dynalloc free
tst dynalloc realloc
```

### CPU scheduling tests

```text
tst MLFQ 0
tst MLFQ 1
tst MLFQ 2
tst priority1
tst priority2
tst mlfq_sc4
```

The `MLFQ` test accepts test numbers `0`, `1`, or `2`. The `mlfq_sc4` test runs the MLFQ Scenario 4 test.

### Other registered tests

The test handler also registers the following test names:

```text
tst 3functions
tst kfreeall
tst kexpand
tst kshrink
tst kfreelast
tst bsd_nice
tst priorityRR <testnumber>
tst str2lower
tst autocomplete
tst pg <arguments>
tst chunks <arguments>
```

Some tests require additional arguments or a particular kernel configuration. Use the usage message printed by the kernel if a command is called with missing or invalid arguments.

> **Testing note:** These are test commands registered in the source code. Their presence in the README does not mean every test has been executed successfully on every machine. Run each test in your own build and inspect its output to verify the result.

## Useful Kernel Commands

At the `FOS>` prompt, the following commands can help inspect and operate the system:

| Command | Purpose |
|---|---|
| `help` | List available kernel commands |
| `kernel_info` | Display kernel information |
| `meminfo` | Display memory information |
| `printall` | Display loaded environments |
| `runall` | Run all loaded programs |
| `killall` | Terminate all environments |
| `sched?` | Display the current scheduler |
| `rep?` | Display the current page-replacement algorithm |
| `kheap?` | Display the kernel heap placement strategy |
| `uheap?` | Display the user heap placement strategy |
| `tst` | Run a registered kernel test |

For the full command list and descriptions, run:

```text
help
```

### Switching scheduling policies

Examples of scheduler commands registered in the kernel command prompt:

```text
schedRR <quantum>
schedMLFQ <number-of-queues> <q0> <q1> ... <starvation-threshold>
schedBSD <number-of-queues> <quantum>
schedPRIRR <number-of-priorities> <quantum> <starvation-threshold>
```

For example, an MLFQ configuration with four queues is entered in this form:

```text
schedMLFQ 4 10 20 30 40 50000
```

The actual values should be selected according to the test scenario you want to run.

## Troubleshooting

### `i386-elf-gcc: command not found`

The cross-compiler is not installed or its `bin` directory is not included in `PATH`. Verify that `i386-elf-gcc` and the related `i386-elf-*` tools can be launched from the same terminal used to run `make`.

### `bochs: command not found`

Install Bochs and make sure its executable is available in `PATH`. On Windows, use a compatible Bochs installation in your WSL/Linux environment, or adapt the supplied batch scripts to your local toolchain layout.

### Build fails after changing a header file

Try a clean rebuild:

```bash
make clean
make
```

### Bochs cannot find the disk image or BIOS files

Run `make bochs` from the project root. Check that the build generated `obj/kern/bochs.img` and that the BIOS/VGA BIOS files referenced by `.bochsrc` remain in the project root.

## Technologies and Tools

- **Programming languages:** C and x86 assembly
- **Build system:** GNU Make
- **Compiler/toolchain:** i386-elf GCC and GNU binutils
- **Emulator:** Bochs
- **IDE project configuration:** Eclipse CDT
- **Version control:** Git and GitHub

## Project Purpose

This project was developed for educational purposes as a practical exploration of operating-system concepts and low-level kernel programming.
