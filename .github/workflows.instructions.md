---
applyTo: ".github/workflows/**"
---
Pin actions to full commit SHAs with a version comment. Top-level `permissions: contents: read`, widen per job only when needed. Use `pull_request`, never `pull_request_target`. Set `timeout-minutes` and `concurrency`. Workflows only call `scripts/*`; no business logic in YAML. Never echo secrets.