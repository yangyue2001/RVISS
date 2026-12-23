#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

set -euo pipefail

expect_config() {
    if ! grep -Fxq -- "$1" "$BUILD_DIR/.config"; then
        echo "$BUILD_DIR/.config: expected '$1'" >&2
        exit 1
    fi
}

check_config() {
    local profile=$1 option ext
    if [[ $profile == default ]]; then
        expect_config '# CONFIG_RVB23 is not set'
    else
        while IFS= read -r option || [[ -n $option ]]; do
            case $option in
                'CONFIG_'*|'# CONFIG_'*) expect_config "$option" ;;
            esac
        done < ".github/$profile.config"
        expect_config 'CONFIG_RV_HAS_B=y'
    fi
    if [[ $profile != sv48 ]]; then
        expect_config '# CONFIG_RV_SV48 is not set'
    fi
    if [[ $profile == rvb23 ]]; then
        for ext in B ZCB ZFA ZICNTR ZIHPM ZICOND ZIMOP ZCMOP ZAWRS \
                   ZIHINTPAUSE ZIHINTNTL ZICBOM ZICBOP ZICBOZ MISALIGNED_NATIVE \
                   SVINVAL SVNAPOT SVPBMT SSTC SSCOFPMF; do
            expect_config "CONFIG_RV_$ext=y"
        done
        expect_config '# CONFIG_RV_ZACAS is not set'
    fi
}

run_profile() {
    local profile=$1
    local -a options=()
    case $profile in
        default) ;;
        extended|sv48|rvb23) options+=("-Dconfig=.github/$profile.config") ;;
        *) echo "Unknown CI profile: $profile" >&2; exit 1 ;;
    esac
    if [[ $CC == clang && ( $profile == extended || $profile == rvb23 ) ]]; then
        options+=('-Db_sanitize=address,undefined')
    fi

    export BUILD_DIR="build/ci/$CC-$profile"
    echo "::group::$CC / $profile"
    just configure "${options[@]}"
    check_config "$profile"
    if [[ $mode == smoke ]]; then
        export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
        just smoke
        "$BUILD_DIR/rviss" --help
    else
        just compile
    fi
    echo "::endgroup::"
}

mode=$1
case $mode in
    build)
        case $2 in
            gcc|clang) export CC=$2 ;;
            *) echo "Expected gcc or clang, got: $2" >&2; exit 1 ;;
        esac
        if [[ $3 == all ]]; then
            for profile in default extended sv48 rvb23; do
                run_profile "$profile"
            done
        else
            run_profile "$3"
        fi
        ;;
    smoke)
        case $2 in
            extended|rvb23) export CC=clang ;;
            *) export CC=gcc ;;
        esac
        run_profile "$2"
        ;;
    *) echo "Unknown CI job: $mode" >&2; exit 1 ;;
esac
