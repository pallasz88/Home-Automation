---
applyTo: "tests/**"
---
Write the failing test first. Name tests `Subject_Condition_ExpectedResult`, Arrange-Act-Assert, one logical assertion. Unit tests: no real network, clock or filesystem. Use the fake clock for time. Assert behavior, not just execution. Never add coverage exclusion markers.