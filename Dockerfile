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

WORKDIR /workspace