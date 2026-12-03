add_lldb_unittest(TargetTests
  ABITest.cpp
  DynamicRegisterInfoTest.cpp
  ExecutionContextTest.cpp
  LocateModuleCallbackTest.cpp
  MemoryRegionInfoTest.cpp
  MemoryTest.cpp
  MemoryTagMapTest.cpp
  ModuleCacheTest.cpp
  PathMappingListTest.cpp
  RegisterFlagsTest.cpp
  RemoteAwarePlatformTest.cpp
  StackFrameRecognizerTest.cpp
  FindFileTest.cpp

  LINK_LIBS
      lldbCore
      lldbHost
      lldbPluginObjectFileBreakpad
      lldbPluginObjectFileELF
      lldbPluginPlatformLinux
      lldbPluginPlatformMacOSX
      lldbPluginPlatformAndroid
      lldbPluginSymbolFileBreakpad
      lldbPluginSymbolFileSymtab
      lldbTarget
      lldbSymbol
      lldbUtility
      lldbUtilityHelpers
    LINK_COMPONENTS
      Support
  )

add_unittest_inputs(TargetTests AndroidModule.so.sym)
add_generated_unittest_inputs(TargetTests FILES
  AndroidModule.so
  AndroidModule.unstripped.so
  TestModule.so
  )
