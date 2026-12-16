# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

cjson_src = '../../install/repo/cJSON'
cmake = find_program('cmake')
cjson_config = custom_target('cjson-configure',
  input: cjson_src / 'CMakeLists.txt',
  output: 'CMakeCache.txt',
  depend_files: west_stamp,
  env: {'CMAKE_POLICY_VERSION_MINIMUM': '3.5'},
  command: [cmake, '-S', meson.current_source_dir() / cjson_src, '-B', '@OUTDIR@', '-G', 'Ninja',
    '-DCMAKE_MAKE_PROGRAM=' + find_program('ninja').full_path(),
    '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_POSITION_INDEPENDENT_CODE=ON',
    '-DCMAKE_POLICY_DEFAULT_CMP0063=NEW', '-DCMAKE_C_VISIBILITY_PRESET=hidden',
    '-DENABLE_PUBLIC_SYMBOLS=OFF', '-DBUILD_SHARED_LIBS=OFF', '-DENABLE_CJSON_TEST=OFF'],
)
cjson_lib = custom_target('cjson',
  input: cjson_config,
  output: 'libcjson.a',
  depend_files: [cjson_src / 'cJSON.c', cjson_src / 'cJSON.h', west_stamp],
  command: [cmake, '--build', '@OUTDIR@', '--target', 'cjson'],
)
cjson_dep = declare_dependency(
  link_with: cjson_lib, include_directories: include_directories(cjson_src),
)
