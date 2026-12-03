add_custom_target(LLDBUnitTests)
set_target_properties(LLDBUnitTests PROPERTIES FOLDER "LLDB/Tests")

add_dependencies(lldb-unit-test-deps LLDBUnitTests)

include_directories(${LLDB_SOURCE_ROOT})
include_directories(${LLDB_PROJECT_ROOT}/unittests)

if (CXX_SUPPORTS_SUGGEST_OVERRIDE_FLAG)
  add_compile_options("-Wno-suggest-override")
endif()

function(add_lldb_unittest test_name)
  cmake_parse_arguments(ARG
    ""
    ""
    "LINK_LIBS;LINK_COMPONENTS"
    ${ARGN})

  if (NOT ${test_name} MATCHES "Tests$")
    message(FATAL_ERROR "Unit test name must end with 'Tests' for lit to find it.")
  endif()

  list(APPEND LLVM_LINK_COMPONENTS ${ARG_LINK_COMPONENTS})

  add_unittest(LLDBUnitTests
    ${test_name}
    ${ARG_UNPARSED_ARGUMENTS}
    )

  add_custom_command(
    TARGET ${test_name}
    POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_CFG_INTDIR}/Inputs)

  target_link_libraries(${test_name} PRIVATE ${ARG_LINK_LIBS})
  if(MS_DEBUGGER)
    # Module destruction calls AscendObjdumpText, including in tests that only
    # depend on lldbCore indirectly. Keep the provider after lldbCore.
    target_link_libraries(${test_name} PRIVATE lldbCore lldbPluginDisassemblerLLVMC)
  endif()
endfunction()

function(add_unittest_inputs test_name inputs)
  foreach (INPUT ${inputs})
    add_custom_command(
      TARGET ${test_name}
      POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E copy ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/${INPUT} ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_CFG_INTDIR}/Inputs
      COMMENT "Copying ${INPUT} to binary directory.")
  endforeach()
endfunction()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# A standalone LLDB build with prebuilt LLVM libraries does not build LLVM
# tools. Build the same yaml2obj tool locally for the unit test inputs.
set(LLDB_UNITTEST_YAML2OBJ yaml2obj)
if(LLDB_BUILT_STANDALONE)
  set(LLDB_UNITTEST_YAML2OBJ lldb-unittest-yaml2obj)
  add_executable(lldb-unittest-yaml2obj EXCLUDE_FROM_ALL
    "${LLVM_MAIN_SRC_DIR}/tools/yaml2obj/yaml2obj.cpp")
  llvm_update_compile_flags(lldb-unittest-yaml2obj)
  llvm_config(lldb-unittest-yaml2obj ObjectYAML Support)
endif()

function(add_generated_unittest_inputs test_name)
  cmake_parse_arguments(ARG "" "OFFSET_SOURCE" "FILES" ${ARGN})
  set(output_dir "${CMAKE_CURRENT_BINARY_DIR}/Inputs")
  get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
  if(multi_config)
    set(output_dir "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/Inputs")
  endif()

  foreach(file IN LISTS ARG_FILES)
    list(APPEND sources "${CMAKE_CURRENT_SOURCE_DIR}/Inputs/${file}.yaml")
    list(APPEND outputs "${output_dir}/${file}")
  endforeach()
  if(ARG_OFFSET_SOURCE)
    set(offset_arg --offset-source "${ARG_OFFSET_SOURCE}")
    list(APPEND outputs "${output_dir}/offset-test.bin")
  endif()

  set(script "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/TestingSupport/generate_inputs.py")
  add_custom_command(
    OUTPUT ${outputs}
    COMMAND "${Python3_EXECUTABLE}" "${script}"
      --yaml2obj "$<TARGET_FILE:${LLDB_UNITTEST_YAML2OBJ}>"
      --output-dir "${output_dir}"
      ${offset_arg} ${sources}
    DEPENDS ${LLDB_UNITTEST_YAML2OBJ} "${script}" ${sources}
    COMMENT "Generating binary inputs for ${test_name}"
    VERBATIM)
  add_custom_target(${test_name}-inputs DEPENDS ${outputs})
  add_dependencies(${test_name} ${test_name}-inputs)
endfunction()

add_subdirectory(TestingSupport)
if (NOT CMAKE_SYSTEM_NAME MATCHES "Windows")
  # FIXME: APITests.exe is not a valid googletest binary.
  add_subdirectory(API)
endif()
add_subdirectory(Breakpoint)
add_subdirectory(Callback)
add_subdirectory(Core)
add_subdirectory(DataFormatter)
add_subdirectory(Disassembler)
add_subdirectory(Editline)
add_subdirectory(Expression)
add_subdirectory(Host)
add_subdirectory(Interpreter)
add_subdirectory(Instruction)
add_subdirectory(Language)
add_subdirectory(ObjectFile)
add_subdirectory(Platform)
add_subdirectory(Process)
add_subdirectory(ScriptInterpreter)
add_subdirectory(Signals)
add_subdirectory(Symbol)
add_subdirectory(SymbolFile)
add_subdirectory(Target)
add_subdirectory(tools)
add_subdirectory(UnwindAssembly)
add_subdirectory(Utility)
add_subdirectory(Thread)
add_subdirectory(ValueObject)

if(LLDB_CAN_USE_DEBUGSERVER AND LLDB_TOOL_DEBUGSERVER_BUILD AND NOT LLDB_USE_SYSTEM_DEBUGSERVER)
  add_subdirectory(debugserver)
endif()
