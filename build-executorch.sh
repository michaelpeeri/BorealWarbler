#!/usr/bin/env bash

# Cross-builds the ExecuTorch runtime for the STM32H5 with the same target flags
# as the SCons build (cmake/arm-none-eabi.cmake). Output: build/executorch-stm32h5

docker run --rm \
  -u "$(id -u):$(id -g)" \
  -v "$(pwd)":/workspace \
  modm-stm32h5:latest \
  bash -c "cmake -S /opt/executorch/executorch -B /workspace/build/executorch-stm32h5 -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=/workspace/cmake/arm-none-eabi.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_POSITION_INDEPENDENT_CODE=OFF \
    -DEXECUTORCH_OPTIMIZE_SIZE=ON \
    -DEXECUTORCH_PAL_DEFAULT=minimal \
    -DEXECUTORCH_BUILD_CORTEX_M=ON \
    -DEXECUTORCH_BUILD_EXECUTOR_RUNNER=OFF \
    -DEXECUTORCH_BUILD_PTHREADPOOL=OFF \
    -DEXECUTORCH_BUILD_CPUINFO=OFF \
    -DEXECUTORCH_USE_DL=OFF \
    -DFLATC_EXECUTABLE=/usr/local/bin/flatc \
    -DCMSIS_NN_LOCAL_PATH=/opt/cmsis-nn \
  && cmake --build /workspace/build/executorch-stm32h5 --target \
    executorch executorch_core portable_ops_lib cortex_m_kernels cortex_m_ops_lib cmsis-nn"
