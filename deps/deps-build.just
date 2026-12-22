# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

set working-directory := '..'

export SOFTFLOAT := justfile_directory() / 'install/repo/berkeley-softfloat-3'
export BUILD_JOBS := env('BUILD_JOBS', num_cpus())
export SPIKE_BUILD_DIR := env('SPIKE_BUILD_DIR', justfile_directory() / 'install/build/spike')

# Refresh pinned sources and publish the headers and static libraries together.
build: _sync _cjson _softfloat

_west:
    test -f .west/config || west init --local deps

_sync: _west
    west update --narrow -o=--depth=1
    mkdir -p install/include/cjson install/include/softfloat install/lib

# Build the optional Spike reference with its own pinned SoftFloat.
spike: _west
    west update --narrow -o=--depth=1 spike
    mkdir -p "$SPIKE_BUILD_DIR" install/refs/spike/lib
    env -C "$SPIKE_BUILD_DIR" "$PWD/install/repo/spike/configure" --prefix="$PWD/install/refs/spike"
    # GCC 11 misdiagnoses std::optional at -O2 in triggers.cc. Keep -Werror.
    make -C "$SPIKE_BUILD_DIR" -j "$BUILD_JOBS" CFLAGS=-g0 CXXFLAGS=-g0 \
        '--eval=triggers.o: private riscv_CFLAGS += -Og' \
        install-hdrs install-config-hdrs libriscv.so
    install -C -m 755 "$SPIKE_BUILD_DIR/libriscv.so" install/refs/spike/lib/

_cjson:
    CMAKE_POLICY_VERSION_MINIMUM=3.5 cmake -S install/repo/cJSON -B install/build/cJSON \
        -G Ninja -U CMAKE_MAKE_PROGRAM \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
        -DCMAKE_POLICY_DEFAULT_CMP0063=NEW -DCMAKE_C_VISIBILITY_PRESET=hidden \
        -DENABLE_PUBLIC_SYMBOLS=OFF -DBUILD_SHARED_LIBS=OFF -DENABLE_CJSON_TEST=OFF
    cmake --build install/build/cJSON --target cjson --parallel "$BUILD_JOBS"
    install -C -m 644 install/repo/cJSON/cJSON.h install/include/cjson/
    install -C -m 644 install/build/cJSON/libcjson.a install/lib/

_softfloat:
    # Upstream Make does not track option changes. Rebuild only on dependency refresh.
    mkdir -p install/build/softfloat
    install -C -m 644 "$SOFTFLOAT/build/Linux-x86_64-GCC/platform.h" install/build/softfloat/
    make -sB -j "$BUILD_JOBS" -C install/build/softfloat \
        -f "$SOFTFLOAT/build/Linux-x86_64-GCC/Makefile" \
        SOURCE_DIR="$SOFTFLOAT/source" SPECIALIZE_TYPE=RISCV \
        '--eval=all: SOFTFLOAT_OPTS += -fPIC -fvisibility=hidden' all
    install -C -m 644 "$SOFTFLOAT/source/include/softfloat.h" \
        "$SOFTFLOAT/source/include/softfloat_types.h" install/include/softfloat/
    install -C -m 644 install/build/softfloat/softfloat.a install/lib/libsoftfloat.a
