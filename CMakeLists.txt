cmake_minimum_required(VERSION 3.10)
project(FileUploadMonitor C)

# Set C standard
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_FLAGS_DEBUG "/ZI /Od /D_DEBUG")
set(CMAKE_C_FLAGS_RELEASE "/O2 /DNDEBUG")

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Define source files
set(MONITOR_SOURCES
    src/upload_monitor.c
)

set(MONITOR_Q2_SOURCES
    src/upload_logger.c
    src/upload_monitor_q2.c
)

set(SERVICE_SOURCES
    src/upload_logger.c
    src/FileUploadMonitorService.c
)

set(INSTALLER_SOURCES
    src/ServiceInstaller.c
)

# Q1: Basic Monitor
add_executable(upload_monitor ${MONITOR_SOURCES})
target_link_libraries(upload_monitor
    ws2_32.lib
    iphlpapi.lib
    psapi.lib
    kernel32.lib
    advapi32.lib
)

# Q2: Enhanced Monitor with Logging
add_executable(upload_monitor_q2 ${MONITOR_Q2_SOURCES})
target_link_libraries(upload_monitor_q2
    ws2_32.lib
    iphlpapi.lib
    psapi.lib
    kernel32.lib
    advapi32.lib
)

# Q3: Service Implementation
add_executable(FileUploadMonitorService ${SERVICE_SOURCES})
target_link_libraries(FileUploadMonitorService
    ws2_32.lib
    iphlpapi.lib
    psapi.lib
    kernel32.lib
    advapi32.lib
)

# Service Installer
add_executable(ServiceInstaller ${INSTALLER_SOURCES})
target_link_libraries(ServiceInstaller
    advapi32.lib
    kernel32.lib
)

# Installation target
install(TARGETS 
    upload_monitor 
    upload_monitor_q2 
    FileUploadMonitorService 
    ServiceInstaller
    RUNTIME DESTINATION bin
)

# Print configuration
message(STATUS "")
message(STATUS "=== File Upload Monitor Build Configuration ===")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C Compiler: ${CMAKE_C_COMPILER}")
message(STATUS "Targets:")
message(STATUS "  - upload_monitor (Q1)")
message(STATUS "  - upload_monitor_q2 (Q2)")
message(STATUS "  - FileUploadMonitorService (Q3)")
message(STATUS "  - ServiceInstaller")
message(STATUS "Output Directory: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "")
