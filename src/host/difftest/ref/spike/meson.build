# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

spike_dir = meson.project_source_root() / 'install/refs/spike'
if not fs.is_file(spike_dir / 'lib/libriscv.so') or not fs.is_file(spike_dir / 'include/riscv/processor.h')
  error('Spike is not installed. Run "just deps spike" before configuring DiffTest.')
endif
add_languages('cpp', native: false)
cpp = meson.get_compiler('cpp')
host_options += ['cpp_std=c++20']
host_sources += files('spike.cc')
# Resolve RVISS's private SoftFloat before Spike's shared library. Their
# exception flags use different TLS conventions.
host_deps += core_deps
host_deps += declare_dependency(
  include_directories: include_directories('../../../../../install/refs/spike/include', is_system: true),
  dependencies: cpp.find_library('riscv', dirs: spike_dir / 'lib', static: false),
)
