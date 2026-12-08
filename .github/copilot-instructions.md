# Copilot Instructions – Home Automation Platform

The full specification is in `docs/SPEC.md`. These are the standing rules that apply to every task. If a task conflicts with them, ask instead of guessing.

## Working method
- Work in phases as defined in `docs/SPEC.md` section 2.1. One PR per phase. Do not start the next phase before the current PR is approved.
- Strict TDD: write a failing test first (`test:` commit), then the minimal code to pass (`feat:`/`fix:` commit), then optionally refactor (`refactor:`). Conventional Commits. No production code without a test that demanded it.
- Never squash or rewrite history in a way that hides the red/green steps.
- Do not add dependencies, frameworks or abstractions that are not in the spec. If one is needed, write an ADR in `docs/adr/` first and explain why.
- Never invent library versions. Use only versions that exist on Conan Center (check with `conan search`).

## Definition of Done (before every hand-off)
- Zero compiler warnings (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`).
- All tests pass, also under ASan/UBSan (and TSan for threaded code).
- clang-format and clang-tidy are clean. Do not disable a check without a justification comment.
- Coverage: 100% line and 100% function (gate), branch target 100%. Never add inline coverage exclusions (`LCOV_EXCL`, `GCOVR_EXCL`) to reach the gate. Exclusions only in the central exclusion file with a justification. Tests must assert behavior, not merely execute lines.
- `conan.lock` is unchanged by a normal build.
- All CI checks in `.github/workflows/ci.yml` are green.
- Docs, OpenAPI and PlantUML diagrams are updated.

## Environment
- Everything builds, tests, lints and runs inside Docker. Use `scripts/` (`build`, `test`, `coverage`, `lint`, `format`, `run`). Native builds outside Docker are not supported.
- CI workflows only call the same `scripts/`. No logic in YAML.

## Architecture
- Clean Architecture: dependencies point inward. Domain knows nothing about HTTP, JSON, spdlog, curl or the filesystem.
- Layers: domain (`ISwitch`, `IPowerMeter`, `HeatingPolicy`, value types, `Result<T>`), application (use cases, `HeatingController`), infrastructure (`IHttpClient`/`CurlHttpClient`, `ShellyGen3Client`, config loader, `IClock`, `IStateStore`, `Poller`), API (handlers + thin HTTP adapter), composition root (`main.cpp`, no logic).
- libcurl only inside `CurlHttpClient`. spdlog never in domain.
- REST API and future voice assistant use the same application use cases. Nothing outside infrastructure talks to a Shelly.
- Errors are typed values (`Result<T>`). No exceptions across layer boundaries. A failed request is never a successful operation. A failed poll never counts as a thermostat cutoff.
- Fail-safe: a backend failure or restart must never change the relay state by itself.
- Thread safety: the poller and the HTTP server run concurrently. Document and test synchronization. No global mutable state.
- Secrets (Shelly password, API token) only from environment variables. Never in config files, logs or test fixtures.

## CMake (modern, target-based)
- Use `target_*` commands only. Do not use global `include_directories`, `add_definitions`, `link_libraries`, `file(GLOB)` for sources, or `set(CMAKE_CXX_FLAGS/CMAKE_CXX_STANDARD ...)`.
- Correct PUBLIC/PRIVATE/INTERFACE visibility, ALIAS targets (`ha::core`, `ha::infra`, ...), `target_compile_features(... cxx_std_20)`, `target_sources` with FILE_SET where suitable.
- Shared flags via INTERFACE libraries `project_warnings`, `project_coverage`, `project_sanitizers`. clang-tidy via the per-target `CXX_CLANG_TIDY` property.
- Dependencies only via `find_package(... CONFIG REQUIRED)` and imported targets. No FetchContent, no vendored code.
- `set()` or cache variables only where no target-based alternative exists, with a one-line comment explaining why.

## Clean code
- Functions: small, one thing, one level of abstraction. Target at most 15 lines, nesting at most 2, at most 3 parameters. No boolean flag arguments, no output parameters, no null, no magic numbers. Command-Query Separation.
- Naming by abstraction level: public/high-level functions have SHORT names (`turnOn`, `status`); private/low-level helpers have LONG, precise names (`parseSwitchStatusFromRpcResponse`).
- Law of Demeter: no train wrecks (`a.b().c().d()`), talk only to direct collaborators (value types and fluent builders excepted). Tell, don't ask.
- Single reason to change per class. Composition over inheritance. Small interfaces. Humble Object for controllers, `main` and curl code.
- RAII, const correctness, `[[nodiscard]]`, `explicit`, rule of zero, no raw owning pointers.
- Comments explain WHY, never WHAT. No commented-out code.
- Style: English everywhere. Types PascalCase, functions camelCase, members with trailing underscore, constants kPascalCase.
- Before each hand-off apply the self-review checklist in `docs/CONTRIBUTING.md` (naming by abstraction level, Law of Demeter, SRP cannot be machine-checked).

## Tests
- GoogleTest + GoogleMock. Names: `Subject_Condition_ExpectedResult`. Arrange-Act-Assert, one logical assertion per test.
- Unit tests use no real network, clock or filesystem (fakes, mocks, temp dirs where unavoidable). Component tests use the in-process fake Shelly server on localhost.
- Heating logic is tested with a fake clock, including multi-day scenarios and both DST transitions.

## GitHub Actions
- Pin third-party actions to full commit SHAs. Least-privilege `permissions`. Use `pull_request`, not `pull_request_target`. `timeout-minutes` and `concurrency` on every workflow/job.
- Never print secrets.