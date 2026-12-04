add_lldb_unittest(IpcMemoryRegistryTests
  IpcMemoryRegistryTest.cpp
  ${LLDB_SOURCE_DIR}/source/Plugins/Process/Linux/DeviceContext/IpcMemoryRegistry.cpp
  LINK_LIBS lldbHost lldbUtility
  )

target_include_directories(IpcMemoryRegistryTests PRIVATE
  ${LLDB_SOURCE_DIR}/source/Plugins/Process/Linux/DeviceContext)

target_compile_definitions(IpcMemoryRegistryTests PRIVATE MS_DEBUGGER=1)
