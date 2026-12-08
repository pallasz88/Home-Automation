#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
validator="$repo_root/scripts/check-commits"
repository=$(mktemp -d)
trap 'rm -rf "$repository"' EXIT
git -C "$repository" init -q -b main
git -C "$repository" config user.name "Commit Validator Test"
git -C "$repository" config user.email "validator-test@example.invalid"
git -C "$repository" commit --allow-empty -qm "chore: base commit"
base=$(git -C "$repository" rev-parse HEAD)
git -C "$repository" commit --allow-empty -qm "fix: valid pull request commit"
head=$(git -C "$repository" rev-parse HEAD)
git -C "$repository" checkout -qb synthetic-merge "$base"
git -C "$repository" merge --no-ff --no-edit "$head" >/dev/null
(cd "$repository" && "$validator" "$base" "$head")
