FROM ghcr.io/astral-sh/uv:0.14.0 AS uv
FROM ubuntu:24.04 AS cpp-docker-common

ARG DEBIAN_FRONTEND=noninteractive
ARG CMAKE_VERSION=4.5.1
ARG CONAN_VERSION=2.36.0
COPY --from=uv /uv /usr/local/bin/uv

RUN apt-get update && apt-get install -y --no-install-recommends \
    binutils build-essential bzip2 ca-certificates ccache cppcheck curl doxygen \
    git gnupg graphviz ninja-build openssh-server python3 python3-pip \
    python3-venv shellcheck sudo tar valgrind \
    && rm -rf /var/lib/apt/lists/*

RUN if id ubuntu >/dev/null 2>&1; then userdel -r ubuntu; fi

RUN curl -fsSL --retry 3 https://apt.llvm.org/llvm-snapshot.gpg.key -o /tmp/llvm.asc \
    && fingerprint="$(gpg --show-keys --with-colons /tmp/llvm.asc | awk -F: '$1 == "fpr" && !found { print $10; found=1 }')" \
    && test "$fingerprint" = 6084F3CF814B57C1CF12EFD515CF4D18AF4F7421 \
    && gpg --dearmor --output /usr/share/keyrings/llvm.gpg /tmp/llvm.asc \
    && echo "deb [signed-by=/usr/share/keyrings/llvm.gpg] https://apt.llvm.org/noble/ llvm-toolchain-noble-22 main" > /etc/apt/sources.list.d/llvm.list \
    && apt-get update \
    && apt-get install -y --no-install-recommends clang-22 clang-format-22 clang-tidy-22 \
       llvm-22-dev libclang-22-dev libclang-rt-22-dev libc++-22-dev libc++abi-22-dev \
    && rm -rf /var/lib/apt/lists/* /tmp/llvm.asc

RUN uv pip install --system --break-system-packages "cmake==${CMAKE_VERSION}" "conan==${CONAN_VERSION}"

RUN git clone --branch clang_22 --single-branch https://github.com/include-what-you-use/include-what-you-use.git /tmp/iwyu \
    && git -C /tmp/iwyu checkout --detach 01a091d16b3dedb808db21f32ed3e761737a3691 \
    && cmake -S /tmp/iwyu -B /tmp/iwyu-build -G Ninja \
       -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++-22 -DCMAKE_PREFIX_PATH=/usr/lib/llvm-22 \
    && cmake --build /tmp/iwyu-build --parallel 2 \
    && cmake --install /tmp/iwyu-build \
    && rm -rf /tmp/iwyu /tmp/iwyu-build

COPY ccache.conf /etc/ccache.conf

FROM cpp-docker-common AS cpp-docker-dev

ARG DEV_USER=dev
RUN apt-get update && apt-get install -y --no-install-recommends vim \
    && rm -rf /var/lib/apt/lists/* \
    && groupadd -f -g 1000 "${DEV_USER}" \
    && useradd --non-unique -m -u 1000 -g 1000 -d "/home/${DEV_USER}" -s /bin/bash "${DEV_USER}" \
    && usermod -a -G adm,cdrom,sudo,dip,plugdev "${DEV_USER}" \
    && echo "${DEV_USER}:${DEV_USER}" | chpasswd \
    && echo "${DEV_USER} ALL=(ALL:ALL) ALL" >> /etc/sudoers \
    && mkdir -p /var/run/sshd

USER ${DEV_USER}
WORKDIR /home/${DEV_USER}

FROM cpp-docker-common AS cpp-docker-ci

ARG CI_USER=ci
RUN groupadd -f -g 1000 "${CI_USER}" \
    && useradd --non-unique -m -u 1000 -g 1000 -d "/home/${CI_USER}" -s /bin/bash "${CI_USER}" \
    && usermod -a -G adm,cdrom,sudo,dip,plugdev "${CI_USER}" \
    && echo "${CI_USER}:${CI_USER}" | chpasswd \
    && echo "${CI_USER} ALL=(ALL:ALL) ALL" >> /etc/sudoers

USER ${CI_USER}
WORKDIR /home/${CI_USER}
