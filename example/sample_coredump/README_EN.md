# msDebug Coredump Analysis Sample

## Overview

This sample demonstrates how to use the **msdebug** tool to load and analyze the AI Core coredump file generated when an operator crashes. It helps you locate the source code position that causes the crash.

## Applicable Scenarios

- An AIC ERR (AI Core exception crash) occurs when an operator runs on the board. You need to analyze the coredump file to locate the cause of the crash.

## Supported Products

- Ascend 950PR&950DT series products
- Atlas A3 series products
- Atlas A2 series products

## Directory Structure

```text
├── sample_coredump/
│   ├── CMakeLists.txt          // Build project file
│   ├── add.asc                 // Ascend C sample implementation (with an injected coredump trigger)
│   ├── data_utils.h            // Data read/write utility
│   ├── scripts/
│   │   ├── gen_data.py         // Test data generation script
│   │   └── verify_result.py    // Result verification script
│   └── README.md               // This document
```

## Sample Description

### Core Logic

This sample implements a vector addition (Add) operator based on the Double Buffer optimization in `add.asc`. The operator uses `LocalMemAllocator` to manage UB memory and uses `SetFlag`/`WaitFlag` for pipeline synchronization.

### Injected Exception

To demonstrate the coredump analysis function, an out-of-bounds write is deliberately injected in the CopyOut stage of the operator:

```cpp
// Line 84 of add.asc:
AscendC::DataCopy(gmC[i * tileSize + 100000000], bufC, tileSize);
// The correct code is: AscendC::DataCopy(gmC[i * tileSize], bufC, tileSize);
```

`+100000000` causes the GM write address to far exceed the range of the actually allocated buffer. This triggers MTE_ERROR and generates a coredump.

---

## Quick Start: From Crash to Fix

### Environment Preparation

Complete the development environment configuration by referring to the official document [Operator Tool Development Environment Installation Guide](https://gitcode.com/Ascend/msot/blob/master/docs/zh/common/dev_env_setup.md).

### Compiling the Operator

Run the following commands in the `sample_coredump/` directory:

```bash
mkdir -p build && cd build
cmake -DCMAKE_ASC_ARCHITECTURES=dav-2201 ..
make -j96
```

> **Note**: CMakeLists.txt has configured `-O2 -g` by default (`-O2` retains inline to obtain the complete call stack, and `-g` retains line number information).

### 1. Trigger a coredump

Set the environment variables to enable exception dump, and then run the operator:

```bash
export ASCEND_DUMP_SCENE="aic_err_detail_dump"
export ASCEND_DUMP_PATH="output"

python3 ../scripts/gen_data.py      # Generate input data
./add                               # Run the operator (it crashes due to the out-of-bounds write)
```

After the operator crashes (exit 1), the coredump file is located in the `output/extra-info/data-dump/0/` directory.

### 2. Load the coredump

```bash
msdebug --core <coredump_file>
```

After the loading, the msdebug interactive interface is displayed. The crash cause is **MTE_ERROR** (Memory Transfer Engine exception), which occurs in the CopyOut operation:

```text
(msdebug) target create --core "<coredump_file>"
Core file '<coredump_file>' (aarch64) was loaded.
[Switching to focus on Kernel _Z8add_demoPhS_S_S_, CoreId <N>, Type aiv]
* thread #1, stop reason = MTE_ERROR
    frame #0: 0x... DataCopyUB2GMImpl<float>(...) at kernel_operator_data_copy_impl.h:104:9
```

### 3. Locate the Exception Code Line

Run `bt` to view the call stack. Frame #3 directly points to the user source code:

```text
(msdebug) bt
* thread #1, stop reason = MTE_ERROR
  * frame #0: ... DataCopyUB2GMImpl<float>(...) at kernel_operator_data_copy_impl.h:104:9
    frame #1: ... DataCopy<float>(...) at kernel_operator_data_copy_intf_impl.h:297:9
    frame #2: ... DataCopy<float>(...) at kernel_operator_data_copy_intf_impl.h:791:5
    frame #3: ... DoubleBufAdd::Process(...) at add.asc:84:13    ← Exceptional code line
    frame #4: ... add_demo(...) at add.asc:104:8
```

Frame #3 locates line 84 of `add.asc`. Confirm that the write address is out of bounds in the CopyOut stage.

### 4. Fix the Code

```cpp
// Before the fix (line 84):
AscendC::DataCopy(gmC[i * tileSize + 100000000], bufC, tileSize);

// After the fix:
AscendC::DataCopy(gmC[i * tileSize], bufC, tileSize);
```

Remove the redundant `+100000000` offset. Recompile and run the program. The program exits normally (exit 0), and the result verification passes.

---

## Debugging Command Reference

The following describes the commands available in coredump mode in detail. All of them are used in the `(msdebug)` interactive interface.

### ascend info summary — Viewing the Crash Summary

Displays the IDs, types, and PC addresses of all crashed cores, and the memory regions contained in the dump file.

```text
(msdebug) ascend info summary
  CoreId  CoreType        PC         DeviceId    ChipType
 *   6       AIV    0x12c0418032e8       0        A2/A3
     7       AIV    0x12c0418032e8       0        A2/A3
     ... (all 8 cores crashed at the same PC)

  Id    DataType                MemType        Addr                  Size
   0    DEVICE_KERNEL_OBJECT       GM        0x12c041800000         295504
   1    STACK                   GM/DCACHE    0xff0000f8000           32768
   ...
```

- **CoreId**: ID of the crashed core. `*` marks the currently focused core.
- **PC**: Program counter value at the time of the crash. If all cores have the same value, the cause is a code logic error.
- **Memory table**: Lists all readable memory regions and addresses in the dump for the `x` command.

### bt — Viewing the Call Stack

Backtraces the function call chain from the crash point (frame #0) to the user call entry.

```text
(msdebug) bt
* thread #1, stop reason = MTE_ERROR
  * frame #0: ... DataCopyUB2GMImpl<float>(...) at kernel_operator_data_copy_impl.h:104:9
    frame #1: ... DataCopy<float>(...) at kernel_operator_data_copy_intf_impl.h:297:9
    frame #2: ... DataCopy<float>(...) at kernel_operator_data_copy_intf_impl.h:791:5
    frame #3: ... DoubleBufAdd::Process(...) at add.asc:84:13
    frame #4: ... add_demo(...) at add.asc:104:8
```

- Frames #0 to #2 are the AscendC library function chain (`DataCopy` → `DataCopyUB2GMImpl`).
- Frame #3 is the user source code `DoubleBufAdd::Process`, which is the call position of the exceptional `DataCopy`.
- Frame #4 is the kernel function entry `add_demo`.

> **Note**: `bt` ensures accuracy only when stop_reason is MTE_ERROR / VEC_ERROR / CUBE_ERROR / CCU_ERROR / FIXP_ERROR. The compilation must use `-g` to display line numbers. You are advised to use `-O2` to retain inline expansion and obtain more stack frames.

### re r — Viewing Registers

Views the program counter (PC) value and the status of other registers at the time of the crash.

```text
(msdebug) re r $PC
                            PC = 0x000012c0418032e8  ... at kernel_operator_data_copy_impl.h:104:9
```

PC points to the address of the crash instruction, which is consistent with frame #0 of `bt`.

### x — Reading Memory

Reads the data in the specified memory region in the dump. The address must be within the range listed by `ascend info summary`.

```text
(msdebug) x -m GM -f float32[] 0x12c041800000 -c 2 -s 32
0x12c041800000: {9.62965086E-35 9.40409829E-38 ...}
0x12c041800020: {1.16839145E-37 1.20746768E-34 ...}
```

| Parameter | Description | Optional Value |
|------|------|--------|
| `-m` | Memory space | `GM`, `UB`, `L1`, `L0A`, `L0B`, `L0C`, `FB`, `STACK` |
| `-f` | Data format | `float32[]`, `float16[]`, `int32[]`, `uint8[]`, and others |
| `-c` | Number of printed rows | Positive integer |
| `-s` | Number of bytes per row | Positive integer |

> **Note**: In coredump mode, only addresses within the dump range can be read. Otherwise, the error "addr is not in range" is reported.

### ascend aiv — Switching the Vector Core

Switches to another crashed Vector core to view the crash status of a different core.

```text
(msdebug) ascend aiv 7
[Switching to focus on Kernel _Z8add_demoPhS_S_S_, CoreId 7, Type aiv]
* thread #1, stop reason = MTE_ERROR
    frame #0: 0x... DataCopyUB2GMImpl<float>(...) at kernel_operator_data_copy_impl.h:104:9
```

### Command Quick Reference Table

| Command | Function | Availability |
|------|------|--------|
| `bt` | Views the call stack and locates the exception line in the source code | ✅ |
| `ascend info summary` | Views the crash summary and memory layout | ✅ |
| `re r $PC` | Views the program counter | ✅ |
| `x -m <space> <addr>` | Reads memory (limited to the dump range) | ✅ |
| `ascend aiv <id>` | Switches the Vector core | ✅ |
| `ascend info cores` | Views core information | ❌ Not supported in coredump |
| `ascend info tasks` | Views Task information | ❌ Not supported in coredump |
| `n` / `s` / `c` | Single-step/continue running | ❌ Not supported for static snapshots |

---

## Process Summary

1. Compile the operator (`-O2 -g`).
2. Set the `ASCEND_DUMP_SCENE` and `ASCEND_DUMP_PATH` environment variables.
3. Run the operator to trigger a coredump.
4. Use `msdebug --core <coredump> ./add` to load and analyze the coredump.
5. Run `bt` to locate the exception line in the source code.
6. Fix the code, and recompile and verify the result.

## Precautions

- You must set `ASCEND_DUMP_SCENE="aic_err_detail_dump"` to generate a coredump file.
- Coredump generation and msdebug debugging are mutually exclusive and cannot be performed at the same time.
- You are advised to compile with `-O2 -g`: `-O2` retains inline expansion to obtain more stack frames, and `-g` retains line numbers.
- In coredump mode, real-time commands such as `ascend info cores`, `n`, `s`, and `c` are unavailable.
- `bt` ensures accuracy only when stop_reason is a hardware exception such as MTE_ERROR or VEC_ERROR.
