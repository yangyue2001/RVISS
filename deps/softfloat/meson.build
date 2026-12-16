# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

softfloat_src = '../../install/repo/berkeley-softfloat-3'
softfloat_host = softfloat_src / 'build/Linux-x86_64-GCC'
platform = fs.copyfile(softfloat_host / 'platform.h')

# Ninja tracks the pinned source revision and command line. Rebuild all objects
# when either changes: the upstream Makefile does not track compiler flags.
softfloat_lib = custom_target('softfloat',
  input: platform,
  output: 'softfloat.a',
  depend_files: [softfloat_host / 'Makefile', west_stamp],
  command: [find_program('make'), '-sB', '-j', run_command('nproc', check: true).stdout().strip(),
    '-C', '@OUTDIR@', '-f', meson.current_source_dir() / softfloat_host / 'Makefile',
    'SOURCE_DIR=' + (meson.current_source_dir() / softfloat_src / 'source'),
    'SPECIALIZE_TYPE=RISCV', '--eval=all: SOFTFLOAT_OPTS += -fPIC -fvisibility=hidden', 'all'],
)
softfloat_dep = declare_dependency(
  link_with: softfloat_lib, include_directories: include_directories(softfloat_src / 'source/include'),
)
