---
applyTo: "src/**/*.{cpp,hpp},include/**/*.hpp"
---
Functions at most 15 lines, nesting at most 2, at most 3 parameters, one abstraction level. Public/high-level names short, private/low-level names long and precise. No train wrecks (Law of Demeter), no bool flag arguments, no null, no output parameters. Return `Result<T>`, never throw across layers. `[[nodiscard]]`, `explicit`, const-correct, RAII. Domain code must not include HTTP, JSON, spdlog, curl or filesystem headers.