# Home Automation Platform

## Development environment

All builds, tests, formatting and static analysis run in the Docker development
image. Do not install or invoke a separate host toolchain.
The image pins Debian Trixie, Clang/LLVM 19.1.7, Conan 2.35.0, and actionlint
1.7.12.

```sh
docker compose build dev
docker compose run --rm dev scripts/build debug
docker compose run --rm dev scripts/test debug
docker compose run --rm dev scripts/lint
docker compose run --rm dev scripts/coverage
scripts/ci test tsan
```

The named `conan-cache` volume persists Conan packages between container runs.
Presets are `debug`, `release`, `coverage`, `asan-ubsan` and `tsan`; Conan
generates each toolchain beneath `build/<preset>/build/<BuildType>` using the
declarative Conan `cmake_layout`. `scripts/build <preset>` installs the locked
dependencies and configures/builds that preset in one command.

Enable the optional local hook with
`git config core.hooksPath .githooks`; it runs the container formatting and
debug-test checks before each commit.
The TSan command uses `seccomp=unconfined` only for that test container because
its runtime must disable ASLR. Other dev and runtime containers keep Docker's
default seccomp profile.

The `linux-arm64-release` Conan profile is intended for native arm64 Docker
builds (buildx/QEMU) or a Raspberry Pi build, not an implicit cross-compile from
an x86_64 host.

## Project status

This repository currently contains the tooling foundation and smoke test.
The 100% line/function coverage gate is active once production C++ sources are
added; until then the coverage job reports that coverage is not applicable.
Application features are delivered in the subsequent implementation phases.
