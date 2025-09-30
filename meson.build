project('interval-map', 'cpp',
  version : '0.1',
  default_options : ['warning_level=3', 'cpp_std=c++20'])

add_project_arguments('-DINTERVAL_MAP_DEBUG', language: 'cpp')

executable('interval-map',
           'main.cpp',
           install : true)

executable('stress-test',
           'stress_test.cpp',
           install : true)
