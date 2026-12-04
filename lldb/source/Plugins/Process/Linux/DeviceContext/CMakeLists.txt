add_lldb_library(lldbDeviceContext
    AclRuntime.cpp
    DeviceContext.cpp
    IpcMemoryRegistry.cpp
    Ascend910BDeviceContext.cpp
    Ascend310PDeviceContext.cpp
    Ascend950DeviceContext.cpp

    LINK_LIBS
      lldbHost
    LINK_COMPONENTS
      Support
)
