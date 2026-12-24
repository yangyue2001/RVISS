# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

set positional-arguments

export BUILD_DIR := env_var_or_default("BUILD_DIR", "build/default")

# Fetch and build the pinned third-party libraries.
mod deps 'deps/deps-build.just'

default:
    @just --list

# Prepare dependencies and configure the selected build directory.
setup: deps::build configure

# Check the latest commit or a revision range such as origin/main..HEAD.
commit-check commits="HEAD^!":
    gitlint --ignore-stdin --commits "$1"

# Check all text except documentation and licenses for CJK characters.
cjk-check:
    python3 .github/actions/source-checks/no-cjk.py

# Check copyright and license declarations in the repository.
license-check:
    reuse lint

# Pass Meson options here, e.g. BUILD_DIR=build/debug just configure --buildtype=debug
configure *options:
    meson setup "$BUILD_DIR" "$@" --reconfigure

_configured:
    @if ! test -f "$BUILD_DIR/build.ninja"; then \
        echo "No build in $BUILD_DIR. Run 'just setup' first, or 'just configure' if dependencies are installed." >&2; \
        exit 1; \
    fi

# Build the configured targets, optionally passing additional Ninja flags.
compile *options: _configured
    ninja -C "$BUILD_DIR" "$@"

# Configure with -Ddifftest=spike after running just deps spike.
difftest *args: compile
    "$BUILD_DIR/rviss" --diff=spike "$@"

# Optimize with LTO and turn off assertions even in an existing release build.
release dir="build/release":
    BUILD_DIR="$1" just configure --buildtype=release -Db_lto=true -Db_ndebug=if-release
    BUILD_DIR="$1" just compile

menuconfig: _configured
    ninja -C "$BUILD_DIR" menuconfig

defconfig: _configured
    ninja -C "$BUILD_DIR" defconfig

run *args: compile
    "$BUILD_DIR/rviss" -b "$@"

# Run a short RV64 program and check the exact bytes sent to the UART.
smoke: compile
    sh .github/smoke.sh "$BUILD_DIR"

# Reproduce a GCC or Clang build job, optionally for just one profile.
ci-build compiler profile="all":
    bash .github/ci.sh build "$1" "$2"

# Reproduce the functional job for default, extended, sv48 or rvb23.
ci-smoke profile="default":
    bash .github/ci.sh smoke "$1"

gdb *args: compile
    gdb -q --args "$BUILD_DIR/rviss" "$@"

compiledb: _configured
    ninja -C "$BUILD_DIR" build.ninja
    ln -sfn "$BUILD_DIR/compile_commands.json" compile_commands.json

format-check base="HEAD":
    git diff --check "$1"
    python3 .github/format.py "$1"

format base="HEAD":
    python3 .github/format.py --fix "$1"

clean:
    if test -f "$BUILD_DIR/build.ninja"; then ninja -C "$BUILD_DIR" clean; fi
