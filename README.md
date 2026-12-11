# FOS Kernel Project

An educational operating-system kernel project built around the FOS framework. The project explores core operating-system concepts through kernel-level implementation, memory management, process scheduling, paging, and inter-process communication.

## Overview

FOS provides a command-line kernel environment in which user environments (processes) can be created, scheduled, and tested. The codebase is organized into kernel components, shared libraries, and user programs used to exercise the implemented functionality.

## Implemented Components

### 1. Kernel Memory Management

- Kernel heap allocation and deallocation through `kmalloc()` and `kfree()`.
- Small allocations handled by the dynamic buddy allocator.
- Larger allocations handled through page-based allocation.
- Physical-to-virtual and virtual-to-physical address translation for kernel heap pages.
- Kernel heap resizing through `krealloc()`.

### 2. User Memory Management

- User heap allocation and deallocation through `malloc()` and `free()`.
- Shared-memory operations through `smalloc()`, `sget()`, and `sfree()`.
- Page allocation and mapping are coordinated with the kernel's paging and fault-handling mechanisms.

### 3. CPU Scheduling

- Round-Robin (RR) scheduling.
- Multi-Level Feedback Queue (MLFQ) scheduling.
- Per-level time quantum configuration for MLFQ.
- Priority-level selection and process demotion after preemption.
- Starvation-threshold configuration.

> Other scheduler interfaces are present in the codebase, but are not listed here as implemented features.

### 4. Paging and Page Replacement

- Page-fault handling and working-set management.
- FIFO page placement and replacement.
- LRU-based working-set management using active and second-level lists.
- Page buffering support and configurable page-replacement settings.

### 5. Inter-Process Communication (IPC)

- Mailbox creation and deletion.
- Connecting and disconnecting from mailboxes.
- Message sending and receiving.
- Message broadcasting.

### 6. Kernel Services and Utilities

- Environment and process management.
- System-call handling.
- Exception and page-fault handling.
- Kernel command prompt and built-in test commands.

## Project Structure

```text
FOS-Kernel-Project/
├── boot/       # Boot and initialization code
├── inc/        # Shared headers and system definitions
├── kern/       # Kernel implementation
│   ├── conc/   # Kernel synchronization and concurrency
│   ├── cpu/    # CPU initialization and scheduling
│   ├── ipc/    # Inter-process communication
│   ├── mem/    # Kernel memory management
│   ├── proc/   # Process and environment management
│   ├── tests/  # Kernel test implementations
│   └── trap/   # Interrupt, exception, and fault handling
├── lib/        # Kernel/user shared library code
├── user/       # User programs and test applications
├── GNUmakefile # Build configuration
└── README.md
```

## Technologies and Tools

- **Language:** C, with x86 assembly for low-level boot and CPU operations
- **Build system:** GNU Make
- **Toolchain:** `i386-elf` GCC and GNU binutils
- **Emulator:** Bochs
- **IDE support:** Eclipse CDT project configuration is included
- **Version control:** Git and GitHub

## Building and Running

The supplied `GNUmakefile` expects an i386 cross-compilation toolchain and Bochs to be installed and available in the environment.

From the project root, on an environment configured with the required tools:

```bash
make
make bochs
```

- `make` builds the project.
- `make bochs` builds the Bochs image if needed and launches Bochs.

To remove generated build files:

```bash
make clean
```

If the cross-compiler uses a prefix other than `i386-elf-`, configure `GCCPREFIX` in the build environment as described in the `GNUmakefile` before building.

## Running Tests

After booting FOS and reaching the `FOS>` command prompt, use the built-in `tst` command with a test name. Test names registered in the current source include:

```text
tst kheap
tst dynalloc
tst MLFQ
tst priority1
tst priority2
```

The available tests are registered in `kern/tests/tst_handler.c`. Some tests may require specific setup or arguments. A test being present in the source does not by itself mean that it has passed; run the relevant test in the current build to verify its result.

## Project Purpose

This project is developed for educational purposes as a practical study of operating-system internals and low-level kernel programming.
