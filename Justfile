# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

set positional-arguments

export BUILD_DIR := env_var_or_default("BUILD_DIR", "build/default")

default:
    @just --list

# Sync dependencies and configure RVISS before building.
setup: deps configure

# Sync pinned sources. Ninja builds the libraries when needed.
deps:
    @command -v west >/dev/null || { echo "West not found. Activate your build environment or see README.md." >&2; exit 1; }
    test -f .west/config || west init --local deps
    west update --narrow -o=--depth=1
    install -C -m 644 deps/west.yml install/.west-manifest

# Check copyright and license declarations in the repository.
license-check:
    reuse lint

# Pass Meson options here, e.g. BUILD_DIR=build/debug just configure --buildtype=debug
configure *options:
    meson setup "$BUILD_DIR" "$@" --reconfigure

_configured:
    @test -f install/.west-manifest || just deps
    @test -f "$BUILD_DIR/build.ninja" || meson setup "$BUILD_DIR"

# Compile the simulator, optionally passing additional Ninja flags.
compile *options: _configured
    ninja -C "$BUILD_DIR" "$@" rviss

menuconfig: _configured
    ninja -C "$BUILD_DIR" menuconfig

defconfig: _configured
    ninja -C "$BUILD_DIR" defconfig

ref: _configured
    ninja -C "$BUILD_DIR" ref

run *args: compile
    "$BUILD_DIR/rviss" -b "$@"

# Run a short RV64 program and check the exact bytes sent to the UART.
smoke: compile
    sh .github/smoke.sh "$BUILD_DIR"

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
