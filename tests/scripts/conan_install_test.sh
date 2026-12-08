#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
temporary_directory=$(mktemp -d)
trap 'rm -rf "$temporary_directory"' EXIT
fake_bin="$temporary_directory/bin"
mkdir -p "$fake_bin" "$temporary_directory/conan"
ln -s "$repo_root/conan.lock" "$temporary_directory/conan.lock"
ln -s "$repo_root/conan/profiles" "$temporary_directory/conan/profiles"

cat > "$fake_bin/conan" <<'STUB'
#!/bin/sh
printf '%s\n' "$@" > "$CONAN_ARGUMENTS_FILE"
STUB
chmod +x "$fake_bin/conan"

(
    cd "$temporary_directory"
    PATH="$fake_bin:$PATH" \
        CONAN_ARGUMENTS_FILE="$temporary_directory/arguments" \
        "$repo_root/scripts/conan-install" debug
)

if ! grep -Fxq -- '--profile:host=conan/profiles/linux-clang-debug' "$temporary_directory/arguments"; then
    printf '%s\n' 'Debug preset must use the debug host profile.' >&2
    exit 1
fi

if ! grep -Fxq -- '--profile:build=conan/profiles/linux-clang-release' "$temporary_directory/arguments"; then
    printf '%s\n' 'Debug preset must use the release build profile.' >&2
    exit 1
fi
