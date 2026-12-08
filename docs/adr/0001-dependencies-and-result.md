# ADR 0001: Dependencies and typed results

- Status: Accepted
- Date: 2026-12-08

## Context

The project needs typed failures without exceptions crossing architectural
boundaries, plus an HTTP client/server, JSON, logging, and test framework.

## Decision

Use Conan 2 with the committed lockfile and these direct dependencies:

| Package | Version | Purpose |
| --- | --- | --- |
| `libcurl` | `8.10.1` | HTTP transport, isolated in `CurlHttpClient` |
| `cpp-httplib` | `0.18.1` | Thin HTTP server adapter |
| `nlohmann_json` | `3.11.3` | Configuration, RPC, and API JSON |
| `spdlog` | `1.14.1` | Application and infrastructure logging |
| `gtest` | `1.15.0` | GoogleTest and GoogleMock |
| `tl-expected` | `1.1.0` | C++20-compatible expected/result value |
| `date` | `3.0.3` | Named time zones and DST-aware calendar conversion |

These versions were confirmed with Conan Center search inside the pinned
development container. Conan's lockfile records exact recipe revisions and
transitive requirements. Static library options are selected through the
Conan recipe configuration. No package is used in the domain unless it is
the `tl::expected` result type.

The dev image includes the matching LLVM 19 coverage tool so `gcovr` can read
Clang-generated coverage data.

## Consequences

HTTP, JSON, logging, and filesystem types stay outside the domain. `Result<T>`
wraps `tl::expected` behind the project's own API. Dependency changes require
a deliberate lockfile update and review.
