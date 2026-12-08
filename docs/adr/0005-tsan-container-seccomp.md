# ADR 0005: TSan's container seccomp exception

- Status: Accepted
- Date: 2026-12-08

## Context

The development image pins Debian Trixie Clang/LLVM 19.1.7. On the observed
WSL2 host (`vm.mmap_rnd_bits=32`), TSan needs to set
`ADDR_NO_RANDOMIZE` through `personality(2)`. Docker's default seccomp profile
blocks that call: the TSan test fails under the default profile and passes
when run with `seccomp=unconfined`.

## Decision

Relax seccomp only for the `scripts/ci test tsan` container invocation. Normal
development, build, and eventual runtime containers retain Docker's default
seccomp profile. No host sysctl is changed.

## Consequences

The TSan CI/local check has a broader syscall allowance than other project
containers, but only for the short-lived test process. The LLVM version and
kernel behavior must be re-evaluated when either the base image or CI runner
changes.
