# Target flags shared with the SCons build (modm/SConscript, release profile).
# Keep in sync with modm/SConscript when the modm target or profile changes.

set(MODM_ARCH_FLAGS
    -mcpu=cortex-m33
    -mfloat-abi=hard
    -mfpu=fpv5-sp-d16
    -mthumb
    -march=armv8-m.main+dsp+fp
)

set(MODM_COMMON_FLAGS
    -fdata-sections
    -ffunction-sections
    -finline-limit=10000
    -fno-builtin-printf
    -funsigned-bitfields
    -funsigned-char
    -fwrapv
    -Os
    --specs=nano.specs
    --specs=nosys.specs
)

set(MODM_C_FLAGS
    -std=gnu2x
)

set(MODM_CXX_FLAGS
    -fno-exceptions
    -fno-rtti
    -fno-unwind-tables
    -fno-use-cxa-atexit
    -fstrict-enums
)

set(MODM_DEFINES
    STM32H5
)
