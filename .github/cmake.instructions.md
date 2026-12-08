---
applyTo: "**/CMakeLists.txt,**/*.cmake,CMakePresets.json"
---
Target-based modern CMake only (`target_*`). No global include/link/definition commands, no `file(GLOB)` for sources, no `set(CMAKE_CXX_FLAGS/STANDARD)`. Explicit PUBLIC/PRIVATE/INTERFACE, ALIAS targets `ha::<module>`. Flags via INTERFACE libs `project_warnings`, `project_coverage`, `project_sanitizers`. clang-tidy via per-target `CXX_CLANG_TIDY`. Dependencies via `find_package(... CONFIG REQUIRED)` and imported targets. Any unavoidable `set()` gets a one-line justification.