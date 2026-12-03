add_lldb_unittest(ObjectFileELFTests
  TestObjectFileELF.cpp

  LINK_LIBS
    lldbPluginObjectFileELF
    lldbPluginSymbolFileSymtab
    lldbCore
    lldbUtilityHelpers
    LLVMTestingSupport
  )

add_generated_unittest_inputs(ObjectFileELFTests
  OFFSET_SOURCE liboffset-test.so
  FILES
  early-section-headers.so
  liboffset-test.so
  )
