message(STATUS "CMSIS root is: ${CMSIS_ROOT}")
message(STATUS "DEVICE is: ${DEVICE}")

if (NOT DEFINED CMSIS_ROOT)
    message(FATAL_ERROR "CMSIS_ROOT vairable not defined! Set this variable to contain path to where CMSIS headers are stored within your vendor SDK!")
endif()

if (NOT DEFINED DEVICE_INCLUDE_FILENAME)
    set(DEVICE_INCLUDE_FILENAME "${DEVICE}.h")
else()
    message(STATUS "Using device include filename: ${DEVICE_INCLUDE_FILENAME}")
endif()

if (NOT DEFINED SYSTEM_INCLUDE_FILENAME)
    set(SYSTEM_INCLUDE_FILENAME "system_${DEVICE}.h")
else()
    message(STATUS "Using system include filename: ${SYSTEM_INCLUDE_FILENAME}")
endif()

if (NOT DEFINED SYSTEM_SOURCE_FILENAME)
    set(SYSTEM_SOURCE_FILENAME "system_${DEVICE}.c")
else()
    message(STATUS "Using system source filename: ${SYSTEM_SOURCE_FILENAME}")
endif()

if (NOT DEFINED STARTUP_SOURCE_FILENAME)
    set(STARTUP_SOURCE_FILENAME "startup_${DEVICE}.c")
else()
    message(STATUS "Using startup source filename: ${STARTUP_SOURCE_FILENAME}")
endif()

if (NOT DEFINED CMSIS_CORE_ROOT)
    # Some HALs don't include CMSIS, so it has to be downloaded and placed separately
    set(CMSIS_CORE_ROOT ${CMSIS_ROOT})
endif()

# Find CMSIS components one by one
file(GLOB_RECURSE DEVICE_INCLUDE ${CMSIS_ROOT}/*/${DEVICE_INCLUDE_FILENAME})
list(LENGTH DEVICE_INCLUDE DEVICE_INCLUDE_LEN)
if (NOT "${DEVICE_INCLUDE_LEN}" EQUAL "1")
    message(SEND_ERROR "Unable to find CMSIS device header ${DEVICE_INCLUDE_FILENAME}! Check if the device name passed in `DEVICE` variable is correct. If device header filename differs from device name (e.g. stm32f4xx.h vs. stm32f411xx) then explicitly specify device include filename in `DEVICE_INCLUDE_FILENAME` variable before including FindCMSIS.")
endif()

file(GLOB_RECURSE SYSTEM_INCLUDE ${CMSIS_ROOT}/*/${SYSTEM_INCLUDE_FILENAME})
list(LENGTH SYSTEM_INCLUDE SYSTEM_INCLUDE_LEN)
if (NOT "${SYSTEM_INCLUDE_LEN}" EQUAL "1")
    message(SEND_ERROR "Unable to find CMSIS system header ${SYSTEM_INCLUDE_FILENAME}! Check if the device name passed in `DEVICE` variable is correct. If system header filename differs from device name (e.g. system_stm32f4xx.h vs. stm32f411xx) then explicitly specify system include filename in `SYSTEM_INCLUDE_FILENAME` variable before including FindCMSIS.")
endif()
file(GLOB_RECURSE CORES_INCLUDE ${CMSIS_CORE_ROOT}/*/core_cm*.h)
file(GLOB_RECURSE SYSTEM_SOURCE RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ${CMSIS_ROOT}/*/${SYSTEM_SOURCE_FILENAME})
file(GLOB_RECURSE STARTUP_SOURCE RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ${CMSIS_ROOT}/*/${STARTUP_SOURCE_FILENAME})

message(STATUS "Device include: ${DEVICE_INCLUDE}")
message(STATUS "System include: ${SYSTEM_INCLUDE}")
message(STATUS "Cortex-M includes: ${CORES_INCLUDE}")
message(STATUS "System source: ${SYSTEM_SOURCE}")
message(STATUS "Startup source: ${STARTUP_SOURCE}")

foreach(FILE IN LISTS DEVICE_INCLUDE SYSTEM_INCLUDE CORES_INCLUDE)
    get_filename_component(INC_DIR "${FILE}" DIRECTORY)
    if (NOT "${INC_DIR}" IN_LIST INCLUDE_DIRS)
        list(APPEND INCLUDE_DIRS "${INC_DIR}")
    endif()
endforeach()

if (NOT CMSIS_LINKER_FILE)
    message(FATAL_ERROR "No linker script file provided in CMSIS_LINKER_FILE variable!")
endif()

if (NOT EXISTS ${CMSIS_LINKER_FILE})
    message(FATAL_ERROR "Linker script ${CMSIS_LINKER_FILE} not found!")
endif()

get_filename_component(CMSIS_LINKER_FILENAME "${CMSIS_LINKER_FILE}" NAME)
# Copy linker file into binary directory, so we can touch it
file(COPY_FILE ${CMSIS_LINKER_FILE} ${CMAKE_BINARY_DIR}/gen.${DEVICE}.ld)

file(WRITE ${CMAKE_BINARY_DIR}/cmsis_conf.h 
    "#pragma once
"
    "#define CMSIS_device_header \"${DEVICE_INCLUDE_FILENAME}\"
"
    )

file(COPY_FILE ${CMAKE_BINARY_DIR}/cmsis_conf.h ${CMAKE_BINARY_DIR}/RTE_Components.h)

set(CMSIS_SRCS ${SYSTEM_SOURCE} ${STARTUP_SOURCE})
add_library(cmsis_headers INTERFACE)
set_property(TARGET cmsis_headers
    PROPERTY
    INTERFACE_INCLUDE_DIRECTORIES ${INCLUDE_DIRS} ${CMAKE_BINARY_DIR})

if (NOT "${CMSIS_SRCS}" STREQUAL "")
    add_library(cmsis_core OBJECT ${CMSIS_SRCS})
    target_link_libraries(cmsis_core PUBLIC cmsis_headers)
endif()


