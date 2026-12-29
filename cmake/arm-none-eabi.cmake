# CMake toolchain for building ExecuTorch for the STM32H523 (Cortex-M33),
# matching the flags used by the SCons build. See cmake/modm-flags.cmake.
#
# Usage: cmake -DCMAKE_TOOLCHAIN_FILE=/workspace/cmake/arm-none-eabi.cmake ...

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_AR arm-none-eabi-ar)
set(CMAKE_RANLIB arm-none-eabi-ranlib)
set(CMAKE_OBJCOPY arm-none-eabi-objcopy)
set(CMAKE_SIZE arm-none-eabi-size)

# Static libraries only: a bare-metal link needs modm's startup and linker script.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

include("${CMAKE_CURRENT_LIST_DIR}/modm-flags.cmake")

string(REPLACE ";" " " _modm_arch "${MODM_ARCH_FLAGS}")
string(REPLACE ";" " " _modm_common "${MODM_COMMON_FLAGS}")
string(REPLACE ";" " " _modm_cxx "${MODM_CXX_FLAGS}")
string(REPLACE ";" " " _modm_c "${MODM_C_FLAGS}")
set(_modm_defines "")
foreach(_define IN LISTS MODM_DEFINES)
  string(APPEND _modm_defines " -D${_define}")
endforeach()

set(CMAKE_C_FLAGS_INIT "${_modm_arch} ${_modm_common} ${_modm_c}${_modm_defines}")
set(CMAKE_CXX_FLAGS_INIT "${_modm_arch} ${_modm_common} ${_modm_cxx}${_modm_defines}")
set(CMAKE_ASM_FLAGS_INIT "${_modm_arch}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_modm_arch} ${_modm_common}")

# Language standard matches SCons: strict C++23, no GNU extensions.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep CMake from adding -O3 and -DNDEBUG. Optimization comes from the
# CMAKE_BUILD_TYPE/EXECUTORCH_OPTIMIZE_SIZE settings in the build script, and
# modm does not define NDEBUG.
set(CMAKE_C_FLAGS_RELEASE "")
set(CMAKE_CXX_FLAGS_RELEASE "")
set(CMAKE_EXE_LINKER_FLAGS_RELEASE "")
