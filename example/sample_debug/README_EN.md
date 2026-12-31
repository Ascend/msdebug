# Introduction to the msDebug Operator On-Device Debugging Sample

## Overview

This sample demonstrates how to use the **msdebug** tool to debug an operator on a device.

## Applicable Scenarios

- When you need to debug operator functions using the debug command. TODO: Enrich the description

## Supported Products

- Ascend 950PR&950DT series products
- Atlas A3 series products
- Atlas A2 series products

## Directory Structure

```text
├── sample_debug/
│   ├── CMakeLists.txt          // Compilation project file
│   ├── debug.asc               // Ascend C sample implementation
│   └── README.md               // This document
```

## Sample Description

### Core Logic

This sample implements a vector addition (Add) operator in `debug.asc`. The execution process of the operator is as follows:

1. The operator moves the input vectors x and y from Global Memory to Local Memory (`AscendC::DataCopy`).
2. The operator performs vector addition on Local Memory (`AscendC::Add`).
3. The operator moves the result vector z from Local Memory back to Global Memory.

## Compilation and Running

### Environment Preparation

For the development environment configuration, refer to the official document [Operator Tool Development Environment Installation Guide](https://gitcode.com/Ascend/msot/blob/master/docs/zh/common/dev_env_setup.md).

### Compiling the Operator

Run the following commands in the `sample_debug/` directory:

```bash
mkdir -p build && cd build
cmake -DCMAKE_ASC_ARCHITECTURES=dav-2201 ..
make -j96
```

After the compilation is complete, the operator binary file `demo` is generated in the `build` directory.

> **Description**: The compilation option `--npu-arch` is configured automatically through CMakeLists.txt. Debugging an operator requires adding `-g -O0` to the compilation parameters (disabling optimization to retain complete debugging information). CMakeLists.txt has configured this option by default.

- Compilation option description

| Option | Available Values | Description |
|------|--------|------|
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `cpu`, `sim` | Running mode: NPU running, CPU debugging, and NPU simulation |
| `CMAKE_ASC_ARCHITECTURES` | `dav-2201` (default), `dav-3510` | NPU architecture: dav-2201 corresponds to the Atlas A2 series products and the Atlas A3 series products. dav-3510 corresponds to the Ascend 950PR&950DT series products |

> **Note:** Before switching the compilation mode, clear the cmake cache. You can run `rm CMakeCache.txt` in the build directory and run cmake again.

### Running the Operator

1. Launch the operator

    Use the msdebug tool to launch the operator:

    ```bash
    msdebug ./demo
    ```

    > **Description**: For the meaning of the msdebug commands, refer to the [msdebug User Guide](https://gitcode.com/Ascend/msdebug/blob/master/docs/zh/user_guide/msdebug_user_guide.md).

    After the tool successfully launches the operator, the following logs are output in the terminal:

    ```text
    msdebug 26.0.0
    (msdebug) target create "demo"
    Current executable set to '/path/to/sample_debug/build/demo' (aarch64).
    ```

    Then the debugging interface is displayed.

2. Debugging interface function demonstration

    msdebug supports an lldb-like debugging command system. The following shows the common commands for on-device debugging and their actual outputs.

### 2.1 Breakpoint Setting and Running Control

  **Set a breakpoint** (`b` / `breakpoint set`):

    ```text
    (msdebug) b debug.asc:45
    Breakpoint 1: where = device_debugdata0`void vec_add_demo<2048u>(float*, float*, float*) + <offset> at debug.asc:45:5, address = 0x<addr>
    ```

  **Run the program** (`r` / `run`):

    ```text
    (msdebug) r
    Process <pid> launched: '/path/to/sample_debug/build/demo' (aarch64)
    [Launch of Kernel _Z12vec_add_demoILj2048EEvPfS0_S0_ on Device 0]
    Process <pid> stopped
    [Switching to focus on Kernel ..., CoreId 32, Type aiv]
    * thread #1, name = 'demo', stop reason = breakpoint 1.2
        frame #0: ... at debug.asc:45:5
    -> 45       AscendC::DataCopy(bufA, gmA, tileSize);
    ```

  **Continue running** (`c` / `continue`): The program continues from the breakpoint until the next breakpoint or the end of the program.

### 2.2 Single-Stepping

  **Step over** (`n` / `next` / `thread step-over`): Executes the current line and stops at the next line.

  ```text
  (msdebug) n
  Process <pid> stopped
  * thread #1, stop reason = step over
  -> 47       AscendC::PipeBarrier<PIPE_ALL>();
  ```

  **Step into** (`s` / `step` / `thread step-in`): Enters a function for debugging.

  ```text
  (msdebug) s
  Process <pid> stopped
  * thread #1, stop reason = step in
      frame #0: ... AscendC::DataCopy<float>(...) at kernel_operator_data_copy_intf_impl.h:772:27
  -> 772      struct DataCopyParams repeatParams;
  ```

  **Step out** (`finish` / `thread step-out`): Finishes executing the current function and returns to the caller.

  ```text
  (msdebug) finish
  Process <pid> stopped
  * thread #1, stop reason = step out
  -> 45       AscendC::DataCopy(bufA, gmA, tileSize);
  ```

### 2.3 Variable Viewing

    **View all local variables** (`var` / `frame variable`):

    ```text
    (msdebug) var
    (float *__gm__) a = 0x000012c0c0015000
    (float *__gm__) b = 0x000012c0c0026000
    (float *__gm__) c = 0x000012c0c0037000
    (AscendC::GlobalTensor<float>) gmA = {
      address_ = 0x000012c0c0015000
      bufferSize_ = 2048
      ...
    }
    (AscendC::LocalTensor<float>) bufA = {
      dataLen = 8192, bufferAddr = 0
      ...
    }
    (AscendC::LocalTensor<float>) bufB = {
      dataLen = 8192, bufferAddr = 8192
      ...
    }
    (AscendC::LocalTensor<float>) bufC = {
      dataLen = 8192, bufferAddr = 16384
      ...
    }
    ```

    **Print a specified variable** (`p` / `print`):

    ```text
    (msdebug) p bufA
    (AscendC::LocalTensor<float>) {
      AscendC::BaseLocalTensor<float> = {
        address_ = (dataLen = 8192, bufferAddr = 0, ...)
      }
      ...
    }
    ```

### 2.4 Call Stack Viewing

  **View the call stack** (`bt` / `thread backtrace`):

  ```text
  (msdebug) bt
  * thread #1, name = 'demo', stop reason = breakpoint 1.2
    * frame #0: 0x<addr> void vec_add_demo<2048u>(a=0x<addr>, b=0x<addr>, c=0x<addr>) at debug.asc:45:5
      frame #1: 0x<addr> void vec_add_demo<2048u>(a=0, b=0, c=0) at debug.asc:43:48
  ```

  **Switch to a stack frame** (`frame select <id>`):

    ```text
    (msdebug) frame select 1
    frame #1: ... void vec_add_demo<2048u>(...) at debug.asc:43:48
    -> 43       AscendC::LocalTensor<float> bufC = ubAlloc.Alloc<float, tileSize>();
    ```

### 2.5 Memory Reading

  **Read Global Memory** (`x -m GM`):

    ```text
    (msdebug) x -m GM -f float32[] 0x12c0c0015000 -c 2 -s 32
    0x12c0c0015000: {0 0.100000001 0.200000003 0.300000012 0.400000006 0.5 0.600000024 0.699999988}
    0x12c0c0015020: {0.800000011 0.900000035 1 1.10000002 1.20000005 1.30000007 1.39999998 1.5}
    ```

  **Read the Unified Buffer** (`x -m UB`):

    ```text
    (msdebug) x -m UB -f float32[] 0x0 -c 2 -s 32
    0x00000000: {0 0.100000001 0.200000003 0.300000012 0.400000006 0.5 0.600000024 0.699999988}
    0x00000020: {0.800000011 0.900000035 1 1.10000002 1.20000005 1.30000007 1.39999998 1.5}
    ```

    > **Description**: The memory spaces supported by `-m` include `GM`, `UB`, `L1`, `L0A`, `L0B`, `L0C`, and `FB`. The `-f` option supports formats such as `float32[]`, `float16[]`, `int32[]`, and `uint8[]`. The `-c` option specifies the number of lines to print, and `-s` specifies the number of bytes per line.

### 2.6 Register Viewing

  **Read the program counter** (`re r $PC`):

    ```text
    (msdebug) re r $PC
                                    PC = 0x<addr>  ... void vec_add_demo<2048u>(...) + <offset> at debug.asc:45:5
    ```

  **Read all registers** (`register read -a`):

    ```text
    (msdebug) register read -a
    Registers:
                                      PC = 0x000012c0412002d4
                                    GPR0 = 0x00000000002cfd70
                                    GPR1 = 0x00000000002cfea0
                                    ...
                                  STATUS = 0x0000000000000000
                                    CTRL = 0x000100000000003c
                                 SYS_CNT = 0x00002da919163baa
                                    ...
    ```

### 2.7 Device and Core Information Query

  **Query Device information** (`ascend info devices`):

    ```text
    (msdebug) ascend info devices
     Device Aic_Num Aiv_Num Aic_Mask     Aiv_Mask
    *     0       0       8      0x0 0xff00000000
    ```

  **Query the core information for operator running** (`ascend info cores`):

    ```text
    (msdebug) ascend info cores
      CoreId  Type  Device Stream Task Block         PC               stop reason
    *  27     aiv      0     42     0     0     0x12c0412002f0         step over
       32     aiv      0     42     0     1     0x12c0412002d4         breakpoint 1.2
       33     aiv      0     42     0     2     0x12c0412002d4         breakpoint 1.2
       ...
    ```

  **Query Task information** (`ascend info tasks`):

    ```text
    (msdebug) ascend info tasks
      Device Stream Task Invocation
    *   0      42     0  _Z12vec_add_demoILj2048EEvPfS0_S0_
    ```

  **Query Stream information** (`ascend info stream`):

    ```text
    (msdebug) ascend info stream
      Device Stream Type
    *   0      42    aiv
    ```

  **Query Block information** (`ascend info blocks` / `ascend info blocks -d`):

    ```text
    (msdebug) ascend info blocks
      Device Stream Task Block
    *   0      42     0     0
        0      42     0     1
        ...
        0      42     0     7
    ```

    The `-d` option displays the source code at the current interruption position of each block:

    ```text
    (msdebug) ascend info blocks -d
    Current stop state of all blocks:

    [* CoreId 27, Block 0]
    * thread #1, stop reason = step over
    -> 47       AscendC::PipeBarrier<PIPE_ALL>();

    [CoreId 32, Block 1]
    * thread #1, stop reason = breakpoint 1.2
    -> 45       AscendC::DataCopy(bufA, gmA, tileSize);
    ...
    ```

### 2.8 Switching the Debugging Focus Core

  **Switch to a Vector core** (`ascend aiv <id>`):

    ```text
    (msdebug) ascend aiv 32
    [Switching to focus on Kernel ..., CoreId 32, Type aiv]
    * thread #1, stop reason = breakpoint 1.2
    -> 45       AscendC::DataCopy(bufA, gmA, tileSize);
    ```

    > **Description**: `ascend aic <id>` is used to switch to a Cube core and is available only in Cube operators. `ascend info threads` and `ascend thread` also apply only to the SIMT (Cube) core scenario.

### 2.9 Command Quick Reference

    | Command | Abbreviation | Function |
    |------|------|------|
    | `breakpoint set -f <file> -l <line>` | `b` | Sets a breakpoint |
    | `run` | `r` | Runs the program |
    | `continue` | `c` | Continues the running |
    | `thread step-over` | `n` / `next` | Steps over |
    | `thread step-in` | `s` / `step` | Steps into |
    | `thread step-out` | `finish` | Steps out |
    | `frame variable` | `var` | Views all local variables |
    | `print <var>` | `p` | Prints a specified variable |
    | `thread backtrace` | `bt` | Views the call stack |
    | `frame select <id>` | — | Switches to a stack frame |
    | `memory read -m <space> -f <fmt> <addr>` | `x` | Reads memory |
    | `register read` | `re r` | Reads registers |
    | `ascend info devices` | — | Queries Device information |
    | `ascend info cores` | — | Queries core running information |
    | `ascend info tasks` | — | Queries Task information |
    | `ascend info stream` | — | Queries Stream information |
    | `ascend info blocks [-d]` | — | Queries Block information |
    | `ascend aiv <id>` | — | Switches to a Vector core |
    | `ascend aic <id>` | — | Switches to a Cube core (Cube operators only) |

## Debugging Process Summary

1. Compile with `-g -O0` to generate the demo binary file.
2. Launch the debugger with `msdebug ./demo`.
3. Set breakpoints, execute step by step, and view variables to locate and fix problems.

## Precautions

- Before debugging an operator, confirm that the compilation options include `-g -O0` (configured by default in CMakeLists.txt). Otherwise, you cannot set breakpoints or view variables.
- It is recommended that you disable compilation optimization (`-O0`) during debugging. Otherwise, variables may be optimized out and cannot be viewed.
