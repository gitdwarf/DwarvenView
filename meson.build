project('dwarvenview', 'c',
  version : '0.5.63',
  default_options : ['warning_level=2', 'c_std=c11'])

# Bumped with the version above; used only by the AppStream release entry.
release_date = '2026-11-02'

conf = configuration_data()
conf.set_quoted('PACKAGE_VERSION', meson.project_version())
configure_file(output : 'config.h', configuration : conf)

# src/ exports dwarvenview_sources and dwarvenview_deps into this scope.
# The target is declared here, not in src/, because meson mirrors the source
# subdirectory into the build tree: declared in src/ it lands in build/src/.
subdir('src')

executable('dwarvenview',
  dwarvenview_sources,
  include_directories : include_directories('.'),
  dependencies : dwarvenview_deps,
  install : true)

subdir('data')

# The tests are a separate repository (gitdwarf/DwarvenView-TestSuite) and archive. Put them in tests/ first.
if get_option('tests')
  if not import('fs').is_dir('tests')
    error('-Dtests=true needs the test suite in tests/: git clone https://github.com/gitdwarf/DwarvenView-TestSuite.git tests (or unpack dwarvenview-tests-' + meson.project_version() + '.zip into this directory).')
  endif
  subdir('tests')
endif
