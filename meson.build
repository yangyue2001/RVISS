# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

project('rviss', 'c',
  meson_version: '>=1.1.0',
  license: 'MulanPSL-2.0',
  license_files: 'LICENSE',
  default_options: ['buildtype=debugoptimized', 'c_std=gnu11', 'werror=true'],
)

fs = import('fs')
# Require the local installation even if the host has a library of the same name.
foreach artifact : [
  'include/cjson/cJSON.h', 'lib/libcjson.a',
  'include/softfloat/softfloat.h', 'include/softfloat/softfloat_types.h', 'lib/libsoftfloat.a',
]
  if not fs.is_file('install' / artifact)
    error('Missing install/' + artifact + '. Run "just deps build" before configuring RVISS.')
  endif
endforeach

cc = meson.get_compiler('c')
libdir = meson.project_source_root() / 'install/lib'
cjson_dep = declare_dependency(
  include_directories: include_directories('install/include/cjson'),
  dependencies: cc.find_library('cjson', dirs: libdir, static: true),
)
softfloat_dep = declare_dependency(
  include_directories: include_directories('install/include/softfloat'),
  dependencies: cc.find_library('softfloat', dirs: libdir, static: true),
)
host_deps = [dependency('libzstd'), cjson_dep]
core_deps = [softfloat_dep, cc.find_library('m')]

python = import('python').find_installation(modules: ['kconfiglib', 'genconfig'])
build_dir = meson.project_build_root()
config_file = build_dir / '.config'
config_input = config_file
fragment = get_option('config')
if fragment != ''
  # Track the fragment and reject invalid assignments before replacing either output.
  fs.read(fragment)
  config_input = meson.project_source_root() / fragment
  validation = run_command(python, '-m', 'genconfig', '--header-path', '/dev/null',
    env: {'KCONFIG_CONFIG': config_input, 'KCONFIG_WARN_UNDEF_ASSIGN': 'y'}, check: true)
  if validation.stderr().strip() != ''
    error(validation.stderr().strip())
  endif
else
  # Resolve Kconfig and relative KCONFIG_ALLCONFIG paths from the source root.
  kconfig = [find_program('env'), '-C', meson.project_source_root(),
             'KCONFIG_CONFIG=' + config_file, python, '-m']
  run_target('menuconfig', command: kconfig + ['menuconfig'])
  run_target('defconfig', command: kconfig + ['alldefconfig'])
endif

# Resolve both consumers from the same configuration and track nested Kconfig files.
inputs = run_command(python, '-m', 'genconfig',
  '--config-out', config_file, '--header-path', build_dir / 'autoconf.h',
  '--file-list', '/dev/stdout',
  env: {'KCONFIG_CONFIG': config_input, 'KCONFIG_AUTOHEADER_HEADER': '#pragma once\n'},
  check: true)
foreach path : inputs.stdout().strip().split('\n')
  fs.read(path)
endforeach
config = import('keyval').load(config_file)

if get_option('native')
  add_project_arguments('-march=native', language: 'c')
endif

ss = import('sourceset')
subdir('src')
includes = include_directories('include')
target_includes = include_directories('src/target/riscv64', 'src/target/riscv64/local_include')

# Share one set of objects; neither the board nor the CLI is part of the core.
core = static_library('rviss_core', common_sources, memory_sources, riscv_sources,
  include_directories: [includes, target_includes], dependencies: core_deps,
  pic: true, gnu_symbol_visibility: 'hidden')

board = meson.project_source_root() / 'src/machine/boards/minimal.json'
# Board parts register through constructors and must be linked directly.
rviss = executable('rviss', 'src/main.c', host_sources, machine_sources,
  link_with: core, include_directories: includes, dependencies: host_deps,
  c_args: '-DRVISS_DEFAULT_BOARD="' + board + '"')

ref = shared_library('rviss_ref', 'src/difftest/ref/ref.c',
  link_with: core, include_directories: [includes, target_includes],
  gnu_symbol_visibility: 'hidden', build_by_default: false)
alias_target('ref', ref)
