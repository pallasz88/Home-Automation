## Summary

Describe the change and its phase.

## Definition of Done

- [ ] Tests added first and passing; relevant debug, ASan/UBSan, and TSan checks pass.
- [ ] Zero compiler, clang-tidy, and clang-format warnings.
- [ ] Coverage gate passes; no inline coverage exclusions.
- [ ] Conan lockfile is unchanged unless this is a dedicated `chore(deps):` change.
- [ ] Documentation, OpenAPI, and PlantUML diagrams are current.
- [ ] CI is green and the PR preserves red/green commits.

## Clean-code self-review

- [ ] Public/high-level names are short and intention-revealing; low-level helpers are precise.
- [ ] Collaborators are direct; no train wrecks.
- [ ] Each class has one reason to change and each function has one level of abstraction.
- [ ] Tests assert behavior and follow Arrange-Act-Assert.
