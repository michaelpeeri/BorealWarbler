FROM ubuntu:24.04
# Build with: sudo docker build -t modm-stm32h5:latest .

ENV DEBIAN_FRONTEND=noninteractive
ENV LC_ALL=C.UTF-8
ENV LANG=C.UTF-8

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    curl \
    git \
    ninja-build \
    cmake \
    g++ \
    python3 \
    python3-pip \
    python3-venv \
    python3-pyelftools \
    xz-utils \
    && rm -rf /var/lib/apt/lists/*

# Install Arm GNU Toolchain (arm-none-eabi, C++23 capable)
ARG ARM_GCC_VERSION=15.2.rel1
RUN ARCH=$(uname -m) && \
    if [ "$ARCH" = "x86_64" ]; then TAR_ARCH="x86_64"; \
    elif [ "$ARCH" = "aarch64" ]; then TAR_ARCH="arm64"; \
    else echo "Unsupported arch: $ARCH" && exit 1; fi && \
    curl -fsSL "https://developer.arm.com/-/media/Files/downloads/gnu/${ARM_GCC_VERSION}/binrel/arm-gnu-toolchain-${ARM_GCC_VERSION}-${TAR_ARCH}-arm-none-eabi.tar.xz" \
      -o /tmp/arm-gcc.tar.xz && \
    mkdir -p /opt/arm-gcc && \
    tar -xf /tmp/arm-gcc.tar.xz -C /opt/arm-gcc --strip-components=1 && \
    rm /tmp/arm-gcc.tar.xz

ENV PATH="/opt/arm-gcc/bin:${PATH}"

# Install lbuild and SCons (isolated or system pip per image policy)
RUN pip3 install --no-cache-dir --break-system-packages lbuild scons

# Clone modm recursively (submodules are required)
RUN git clone --recurse-submodules --jobs 8 --depth 1 https://github.com/modm-io/modm.git /opt/modm

# ExecuTorch runtime source, pinned. The directory must be named "executorch".
# Only the submodules used by the bare-metal core build are fetched.
ARG EXECUTORCH_VERSION=v1.7.0
RUN git clone --depth 1 --branch ${EXECUTORCH_VERSION} https://github.com/pytorch/executorch.git /opt/executorch/executorch && \
    cd /opt/executorch/executorch && \
    git submodule update --init --depth 1 -- third-party/json third-party/gflags third-party/flatbuffers third-party/flatcc backends/xnnpack/third-party/FXdiv

# CMSIS-NN, pinned. Passed to ExecuTorch as CMSIS_NN_LOCAL_PATH so configure
# does not fetch it from GitHub.
ARG CMSIS_NN_VERSION=v8.1.0
RUN git clone --depth 1 --branch ${CMSIS_NN_VERSION} https://github.com/ARM-software/CMSIS-NN.git /opt/cmsis-nn

# flatc runs on the build machine to generate ExecuTorch's schema headers. Build
# it natively here; the cross toolchain must not be used for host tools.
RUN cmake -S /opt/executorch/executorch/third-party/flatbuffers -B /opt/flatc-build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DFLATBUFFERS_BUILD_TESTS=OFF -DFLATBUFFERS_INSTALL=OFF && \
    cmake --build /opt/flatc-build --target flatc && \
    install -m 0755 /opt/flatc-build/flatc /usr/local/bin/flatc && \
    rm -rf /opt/flatc-build && \
    flatc --version

# ExecuTorch's kernel codegen imports torchgen, which ships with PyTorch.
# Fetch only torchgen/ and the ATen YAML files it reads, at the commit
# ExecuTorch pins for its CI. PyTorch copies the YAML files into
# torchgen/packaged/ only at its own build time, so copy them here.
ARG PYTORCH_COMMIT=27e20e8715c941909a0fabc8d9efb408936a04b1
RUN git init -q /opt/pytorch && cd /opt/pytorch && \
    git remote add origin https://github.com/pytorch/pytorch.git && \
    git sparse-checkout set torchgen aten/src/ATen/native/native_functions.yaml aten/src/ATen/native/tags.yaml && \
    git fetch -q --depth 1 origin ${PYTORCH_COMMIT} && \
    git checkout -q FETCH_HEAD && \
    mkdir -p torchgen/packaged/ATen/native && \
    cp aten/src/ATen/native/native_functions.yaml aten/src/ATen/native/tags.yaml torchgen/packaged/ATen/native/ && \
    rm -rf .git aten && \
    apt-get update && apt-get install -y --no-install-recommends python3-yaml python3-typing-extensions && \
    rm -rf /var/lib/apt/lists/* && \
    PYTHONPATH=/opt/pytorch python3 -c "import torchgen, yaml, typing_extensions"

ENV PYTHONPATH="/opt/pytorch"

WORKDIR /workspace