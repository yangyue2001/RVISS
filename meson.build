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
west_manifest = 'install/.west-manifest'
if not fs.is_file(west_manifest) or fs.read(west_manifest) != fs.read('deps/west.yml')
  error('Dependencies missing or out of date. Run "just deps" first.')
endif

west_stamp = files(west_manifest)
subdir('deps/cjson')
subdir('deps/softfloat')
deps = [dependency('libzstd'), cjson_dep, softfloat_dep, meson.get_compiler('c').find_library('m')]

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
core = ss.source_set()
subdir('src')
sources = core.apply(config, strict: false).sources()
includes = include_directories('include', 'src/target/riscv64', 'src/target/riscv64/local_include')
board = meson.project_source_root() / 'src/machine/boards/minimal.json'
board_arg = '-DRVISS_DEFAULT_BOARD="' + board + '"'

rviss = executable('rviss', 'src/main.c', sources,
  include_directories: includes, dependencies: deps, c_args: board_arg)

ref = shared_library('rviss_ref', 'src/difftest/ref/ref.c', sources,
  include_directories: includes, dependencies: deps, c_args: board_arg,
  gnu_symbol_visibility: 'hidden', build_by_default: false)
alias_target('ref', ref)
