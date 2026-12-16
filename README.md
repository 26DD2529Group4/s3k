# Memory Bitflip Resistence on S3K

This project is built from https://github.com/kth-step/s3k/tree/2026-sys-sec as part of the 2026 KTH Project Course on Operating Systems and Compiler Support for Security (DD22529).

Students (Group 4):  
Lou REINA--KUNTZIGER (LouReinaK)  
Rayan BELAHCENE (NakoGH)

The goal of this project is to add the ability to resist bitflips on a set region of memory.
The chosen implementation uses SECDED (Single Error Correction, Double Error Detection). The design decisions are detailed in the [Design decisions](#design-decisions) section.

## Introduction to sk3

S3K is an experimental bare-metal capability-based separation kernel for RISC-V, built for safety- and security-critical systems such as avionics.
It supports dynamic partitioning with strict spatial and temporal isolation. The kernel is implemented in C and assembly with a small trusted computing base (TCB) and minimal hardware requirements (RISC-V PMP, machine mode and user mode).

Trusted user processes can dynamically create and destroy partitions. Time is a first-class capability for time-driven cyclic schedules. Memory capabilities configure the RISC-V PMP for dynamic spatial isolation. Monitor capabilities let trusted processes supervise and reconfigure others (boot, health checks, recovery). IPC capabilities move data, capabilities, and execution time donations between partitions.

Using the temporal fence instruction (see [PULP's CVA6 implementation](https://github.com/pulp-platform/cva6)), S3K provides time protection between partitions, reducing covert channels from core-local microarchitectural state. To mitigate off-core channels, pair S3K with hardware or platform measures such as cache partitioning, scratchpad/SRAM usage, or flushing shared resources on partition switches.

For additional information on s3k, see the original repo https://github.com/kth-step/s3k.

## Repository Organization

- `cross/` : Cross-compilation configuration files.
- `kern/` : Kernel source code and header files.
- `lib/` : Kernel API library (libs3k).
- `projects/` : Projects using S3K capabilities.
  - `projects/demo` : Implementation of the bitflip resistance feature.
- `scripts/` : Build and development scripts (e.g., Docker wrapper).
- `API.md` : Kernel API documentation.
- `LICENSE` : License file.
- `meson.build` : Meson build configuration.
- `meson.options` : Kernel build options.
- `README.md` : This file.
- `Projet_Spects.pdf` :  Initial Bitflip project specifications.

## Compilation instructions for Bitflip Project

Requirements: Docker (rootless).

```bash
./scripts/docker.sh
cd projects/demo
meson setup builddir --cross-file=../../cross/rv64imac.ini
ninja -C builddir
ninja -C builddir qemu-run
```

For easier compilation, the following aliases were defined:

```bash
./script/docker.sh
cd projects/demo
build
run
```

## Design decisions

### Scope and assumptions

The project aims to detect and correct bitflips in process memory. The initial specification also considered protecting instructions and critical registers, but the project scope was narrowed to memory data. We assume that CPU registers, the cache, CPU execution, and physical PMP registers are not affected by bitflips. The design protects a selected memory region rather than all system memory, since an application may only need protection for specific data. Since the compute overload would be too important, we do not aim to protect executable memory.

The demo models an adversary in a separate application that flips bits in the specific region. This makes corruption observable without claiming to model every possible hardware fault or attack.

### Error-correction code

Several approaches were considered:

- A backup or checksum plus backup is simple and can detect corruption, but requires a lot of extra memory. A backup can itself be corrupted, and a checksum alone cannot identify which data bit to repair. For maximum garanties, we would need to keep 3 versions of the same memory to maximize the chances of being able to correct bitflips.
- Basic Hamming codes use data parity bits for minimal memory overhead, by only correct one bit. SECDED adds an overall parity bit, allowing correction of a single-bit error and detection of a two-bit error. More complex BCH codes can handle more errors, at the cost of greater complexity.

The project chose SECDED as a compromise between memory overhead and implementation complexity. It protects each 64-bit machine word with eight parity bits (seven Hamming parity bits and one overall parity bit). A single-bit error can be corrected; a double-bit error is detected but not corrected. The design does not guarantee safe recovery from larger numbers of errors. This desicion has been made under the assumption that the most likely scenario is a 0-bit error, followed by a single-bit error event, that double-bit errors rarely happen and that the probability of more than 2 errors is negligeable. Parity bits are kept outside the protected region, but can also be corrected by design.

### Monitoring strategy

The two considered interfaces were explicit protection requests from the application and transparent interception of memory accesses. Explicit requests would be simpler, but require application code to cooperate. The chosen design is transparent: access to the protected region is mediated by memory-access exceptions, rather than asking the application to call the monitor for each operation.

Checks could be performed periodically, for example at the start of each major frame, or on every read and write. Periodic checks have lower overhead but leave a window in which errors can accumulate or be read. Our design therefore checks each and every single memory access, accepting the additional runtime cost. To keep that cost bounded, the checks apply only to the selected region, not to the application's code.

For a protected read, the process raises an exception due to the lack of read capability, the handler disassembles the faulting instruction, checks the corresponding word against its stored parity, and corrects a single-bit error before allowing the read to complete. For a write, it computes and records parity for the resulting word. The handler grants only the temporary memory permission needed for that operation, executes the access once, revokes the permission, and advances the saved program counter by the decoded instruction length before resuming the program. If an error cannot be corrected, or handling otherwise fails, the protected application must stop rather than continue with potentially corrupted data.

## Demonstration

`projects/demo` displays a target program that reads memory and an adversary program that simulates bitflips. The goal of this demo is to show how bitflip protection works.

The demo uses three applications: App1 sets up and schedules the other applications, App2 is the target application, and App3 is the fault injector. App2 makes explicit use of the trap-handler interface for the first demonstration : keeping the handler there avoids adding a client-server mechanism where S3K can deliver App2's memory exception to App1. Moving the handler into a separate monitor process is future work.

See dedicated README for more details.

## Tutorials

Theses tutorials are traces of the original S3K repository, demonstrating usage of S3K capabilities.
They do not concern the present project.

## Limitations

* SECDEC by definition only corrects with one bitflip and detects up to two.
* We cannot address the integrity of executable code.
* The integrity of the trap handler's code and stack is not garantied, which means that bitflips can happen inside the process and compromise the bitflip verification/correction.
* Compressed instructions are not covered by the trap handler's decoder.  

## Future Work

- Currently the trap handler is called and run in the samme process app2. This involves that app2 owns its own monitor. This design was chosen for the initial prototype for simplicity but needs to be fixed.  
TODO: Implement the trap handler in a separate process that monitors all the other processes. This implies a way to catch the exception raised by the target process due to lack of RW capabilities inside the monitoring process, probably using IPC.

- SECDEC can only correct one bitflip and detect two. If one data word is left unchecked (and potentially repaired) too long because it is not accessed, the probability of having more than one bitflip increases.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

# Presentation

[This](Bitflip_Resistance.pdf) is the slideshow used for the 70% project advancement presentation on 2026-12-16.
