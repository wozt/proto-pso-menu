project('pso-menu-subproject-example', 'c', default_options : ['c_std=c11'])

# Place this repository at subprojects/proto-pso-menu in a consuming project,
# or provide it through a Meson wrap. The exported pso_dep is the public SDL UI.
pso_dep = dependency('psomenu', fallback : ['proto-pso-menu', 'pso_dep'])
executable('pso-subproject-host', 'main.c', dependencies : pso_dep)
