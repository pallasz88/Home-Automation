FROM debian:trixie-slim AS dev

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install --no-install-recommends --yes \
        build-essential \
        ca-certificates \
        clang-19=1:19.1.7-3+b1 \
        clang-format-19=1:19.1.7-3+b1 \
        clang-tools-19=1:19.1.7-3+b1 \
        clang-tidy-19=1:19.1.7-3+b1 \
        cmake \
        curl \
        gcovr \
        git \
        golang-go \
        jq \
        libclang-rt-19-dev=1:19.1.7-3+b1 \
        llvm-19=1:19.1.7-3+b1 \
        ninja-build \
        pkg-config \
        plantuml \
        python3 \
        python3-dev \
        python3-pip \
        python3-venv \
        tzdata \
        unzip \
        zip \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m venv /opt/conan \
    && /opt/conan/bin/pip install --no-cache-dir conan==2.35.0

RUN go install github.com/rhysd/actionlint/cmd/actionlint@v1.7.12

RUN git config --system --add safe.directory /workspace

ENV PATH="/root/go/bin:/opt/conan/bin:${PATH}"
WORKDIR /workspace
CMD ["bash"]
