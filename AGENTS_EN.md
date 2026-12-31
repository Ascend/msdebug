# AGENTS.md

This file is loaded by AI coding assistants. It focuses on **fast locating and analysis when a msDebug problem occurs**. It includes the repository positioning, the component architecture and data flow, a quick reference from symptom to locating path, logs and error codes, a key file index, and compilation and test commands.

## 1. Repository Positioning

MindStudio Debugger (msDebug) is an **Ascend NPU operator debugging tool** built based on LLVM/LLDB. It is used to debug operator programs that run on the NPU side (Ascend C operators: Vector/Cube/Mix).

- This repository is a **fork of the LLVM monorepo** (including llvm/clang/lld/lldb/compiler-rt) with Ascend customization code added.
- **The customization code is guarded by the `MS_DEBUGGER` macro / the `MS_DEBUGGER=1` CMake variable during compilation**. This is the first sign that distinguishes "upstream code" from "customization code". When you locate a problem, **check the code with `MS_DEBUGGER` first**.
- Output: a self-extracting `.run` installation package (`mindstudio-debugger_<version>_<arch>.run`), which is archived to `artifacts/`.

## 2. Three Questions for Fast Locating

When you receive a msDebug problem, narrow the scope by the following three questions, and then go to the corresponding section:

1. **Which end does the problem occur on?** msDebug has a three-end architecture: `client (frontend)` + `server (lldb-server backend)` + `runtime_stub (injection library)`, plus the `NPU driver`.
2. **Which stage does the problem occur in?** Startup/environment check → device enabling → kernel reporting → breakpoint/single-step → read/write/display.
3. **Which action fails?** A breakpoint is not hit, single-step is abnormal, a variable, memory, or register cannot be read, or an error code is reported.

## 3. Component Architecture and Data Flow

```text
┌────────────────────────┐    GDB Remote Protocol    ┌───────────────────────────────┐
│ client (msdebug /      │◄─────────────────────────►│ server (lldb-server)          │
│ msdebug-mi)            │  qDevice*/m/x/Z/z/s/c ...  │  GDBRemoteCommunicationServerLLGS│
│ CommandObject*         │                           │  AscendProcessLinux            │
│ ProcessGDBRemote       │                           │  AscendThreadLinux             │
└────────────────────────┘                           │  AscendCommunicationServer     │
                                                     │  DeviceContext ── ioctl(SQ/CQ) │
┌────────────────────────┐    Unix Domain Socket     │        └───────► NPU driver   │
│ runtime_stub           │◄─────────────────────────►│  (ts_debug.ko / DEBUGGER_API) │
│ libruntime_stub.so     │  MSOP_SOCKET_PATH         └───────────────────────────────┘
│ (LD_PRELOAD injection) │
│ Hijacks rt*/aclrt* API │
└────────────────────────┘
```

Debugging data flow:

1. The operator process starts with `LD_PRELOAD=libruntime_stub.so`, and the CANN runtime APIs are hijacked.
2. `rtSetDevice` → the stub reports device information → the server creates a `DeviceContext` (`Factory::GetDeviceContext` instantiates it based on soc_version).
3. `rtDevBinaryRegister` → the stub parses the kernel (SHA256/name/offset/ELF) and caches it.
4. `rtKernelLaunch` → the stub reports the kernel binary and `pc_base_addr` → the server enqueues it → the client pulls it and parses breakpoints.
5. A breakpoint is hit → the listening thread of `DeviceContext` receives `INTERRUPT_EVENT` → `MonitorBreakpoint` → reports to the client.
6. A frontend command (read/write/single-step/continue) → `AscendProcessLinux` → `DeviceContext` → driver → device.

## 4. Quick Reference from Symptom to Locating Path

| Symptom | Most Likely Layer | Check Here First |
|------|-----------|----------|
| Startup fails immediately, and `0x10000`/`0x10100`/`0x20102` is reported | stub environment | `lldb/tools/msdebug/runtime_stub.cpp` (`StubInit`/`EnvCheck`/`OpenRtLib`) |
| `DRIVER_NOT_FOUND_ERR` is reported, or the device is occupied | driver | `DeviceContext::Init`, `/dev/drv_debug`, `/proc/debug_switch` |
| A breakpoint is not hit | kernel reporting/breakpoint | `runtime_stub.cpp` (`rtKernelLaunch`→`SendKernelInfo`), `AscendProcessLinux::HandleStubKernelInfo`, `SetDevice*Breakpoint`, and address parsing `pc_base_addr` |
| Single-step/continue is abnormal | ThreadPlan / DeviceContext | `ThreadPlanStep*.cpp`, `AscendProcessLinux::SingleStep/Resume`, `DeviceContext::SingleStep/Resume` |
| Variable printing fails | DWARF/expression/memory | `SymbolFileDWARF::ParseVariableDIE` (`DW_AT_address_class`), `DWARFExpression::Evaluate`, `Value::GetValue` |
| Memory read fails (`memory read`) | address class routing | `AscendProcessLinux::ReadMemoryWithoutTrap`, `DeviceContext::ReadMemory/ReadGlobalMemory/ReadLocalMemory` |
| Register read fails | register table/driver | `RegisterInfoPOSIX_ascend*`, `DeviceContext::ReadRegister` |
| Communication fails or hangs | socket | `AscendCommunicationServer/Client`, `AscendDomainSocket`, `MSOP_SOCKET_PATH` |
| The status is disordered for multiple operators or multiple launches | status management | `MapManager`, `HijackedLayerManager`, `m_device_binary_info_que` |

## 5. Logs and Collection Methods

### 5.1 stub Logs (Debugged Process)

- Set the environment variable `DEBUGGER_RT_STUB_LOG=1` to enable the logs. The logs are directly printed to stdout through `printf` (`RT_STUB_LOG_INFO/WARNING/ERROR`, see `rt_stub_log.h`).
- Logs at key points: `rtSetDevice`, `rtKernelLaunch`, `SendKernelInfo`, and socket sending and receiving.

### 5.2 server Logs (lldb-server)

- Use LLDB log commands in the msdebug interactive interface. Common categories: `posix`, `process`, `breakpoints`, `thread`, `step`, `modules`, `dynamic-loader`, and `lldb`.
- For example: `log enable lldb process` and `log enable lldb breakpoints`.
- Source code log macros: `GetLog(POSIXLog::Process)`, `GetLog(LLDBLog::Process)`, `GetLog(LLDBLog::Breakpoints)`, and `GetLog(LLDBLog::Step)`.

### 5.3 Environment/Prerequisite Check

- The driver node `/dev/drv_debug` must exist (`EnvCheck`).
- The debugging switch `/proc/debug_switch` must be `debug_switch_status = 1`.
- `$ASCEND_TOOLKIT_HOME` must exist, and `lib64/libruntime.so` must be loadable.
- Obtain the socket path: `MSOP_SOCKET_PATH=/tmp/msop_connect.{pid}.{timestamp}.sock`.

## 6. Error Code Quick Reference (`rt_stub_log.h`)

| Range | Meaning |
|------|------|
| `0x10000` | Environment variable error (`ASCEND_TOOLKIT_HOME` or the socket path is missing) |
| `0x10100~0x1013F` | rt/aclrt/hal symbol loading fails (`dlsym` fails, mostly because the CANN version does not match) |
| `0x10200` | The device ID is occupied, or multiple set device operations are inconsistent |
| `0x20000~0x20009` | An rt/aclrt API call returns an exception |
| `0x20100` | lldb reply exception |
| `0x20102` | `DRIVER_NOT_FOUND_ERR`: the debugging KO is not found |
| `0x20200` | `OPEN_KO_ERR`: opening the driver fails (the device is occupied) |
| `0x20202` | `INIT_DEBUG_MODE_ERR` (Profiling/Coredump and debugging are mutually exclusive) |
| `0x20204` | `UNSUPPORTED_SOC_TYPE_ERR`: the chip is not supported |
| `0x20205~0x20209` | The server fails to parse the stub message (device/kernel/stream/header/ipc) |

## 7. Key File Index

| Component | Directory/File | Function |
|------|-----------|------|
| stub | `lldb/tools/msdebug/runtime_stub.cpp` | Hijacks `rt*` APIs and reports device/kernel information |
| stub | `lldb/tools/msdebug/aclrt_stub.cpp` | Hijacks `aclrt*` APIs |
| stub | `lldb/tools/msdebug/AscendCommunicationClient.cpp` | socket client |
| stub | `lldb/tools/msdebug/rt_stub_log.h` | Error code table + log macros |
| server | `lldb/source/Plugins/Process/Linux/AscendProcessLinux.cpp/.h` | Operator process abstraction (core) |
| server | `lldb/source/Plugins/Process/Linux/AscendThreadLinux.cpp/.h` | Device thread |
| server | `lldb/source/Plugins/Process/Linux/AscendCommunicationServer.cpp/.h` | socket server + message parsing |
| server | `lldb/source/Plugins/Process/Linux/DeviceContext/DeviceContext.cpp/.h` | Driver encapsulation (SQ/CQ commands) |
| server | `lldb/source/Plugins/Process/Linux/DeviceContext/Ascend{910B,950,310P}DeviceContext.cpp` | SoC adaptation |
| server | `lldb/source/Plugins/Process/gdb-remote/GDBRemoteCommunicationServerLLGS.cpp` | GDB protocol processing (qDevice*/m/x) |
| Common | `lldb/include/lldb/Utility/MessageDefines.h` | Message structures shared by the three ends |
| Register | `lldb/source/Plugins/Process/Utility/RegisterInfoPOSIX_ascend*` | Register table |
| Command | `lldb/source/Commands/CommandObjectAscend.cpp` | ascend series commands |
| Step | `lldb/source/Target/ThreadPlanStep*.cpp` | step in/over/out |

## 8. Compilation and Testing

Entry `python build.py`:

| Command | Description |
|------|------|
| `python build.py` | Full build (pulls dependencies + Release compilation + packaging) |
| `python build.py local` | Skips dependency download (recommended for incremental development) |
| `python build.py test` | Pulls dependencies + compiles + runs unit tests |
| `python build.py test local` | Skips dependencies + compiles + runs unit tests |

- Build directories: `build/` (product) and `build_ut/` (unit tests, `ENABLE_LLDB_TESTS=ON`).
- Subprojects: `ncurses → libedit → llvm_project (lldb/lldb-server/runtime_stub) → msdebug_mi → package`.
- Outputs: `output/` → `artifacts/`.
- The pre-commit hook automatically fixes trailing spaces. **After the fix, run `git add` again before you commit**.

## 9. Commit and Branch Conventions

- Commit message style: Chinese prefixes `[feature]` / `[bugfix]` / `[doc]`, for example, `[bugfix] 修复断点不命中：...`.
- Keep the `MS_DEBUGGER` guard for changes as much as possible to avoid polluting the upstream code.
- The documentation wiki is located in `docs/wiki/` (topics such as information exchange, breakpoint/single-step, and variable/register/memory read and write).

## 10. Minimum Step Checklist for Locating Problems

1. Confirm the environment: `/dev/drv_debug`, `/proc/debug_switch`, `$ASCEND_TOOLKIT_HOME`, and whether the driver/HDK is ready.
2. Enable logs: `DEBUGGER_RT_STUB_LOG=1` (stub) + `log enable lldb process` (server).
3. Reproduce and collect: `[Launch of Kernel ...]` or an error code printed by the stub, server logs, and socket messages.
4. Locate the layer and file by referring to the error code table (§6) and the symptom quick reference table (§4).
5. In the corresponding file, use the `MS_DEBUGGER` keyword to quickly locate the customization logic, and sort out the cause and effect based on the data flow (§3).
