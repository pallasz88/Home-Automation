# Contributing

## Build and test

Use the Docker development image for all project commands:

```sh
docker compose build dev
docker compose run --rm dev scripts/test debug
docker compose run --rm dev scripts/test asan-ubsan
scripts/ci test tsan
docker compose run --rm dev scripts/lint
docker compose run --rm dev scripts/coverage
```

Before creating a phase hand-off, review:

- Public and high-level names express intent; low-level helpers state their
  operation precisely.
- Collaborators are direct dependencies; avoid train wrecks.
- Each class has one reason to change and each function has one level of
  abstraction.
- Tests assert behavior and follow Arrange-Act-Assert.
- The lockfile is unchanged by normal builds.
