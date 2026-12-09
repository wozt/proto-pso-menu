project('proto-pso-menu','c',version:'1.0.0-rc1',license:'GPL-3.0-only',default_options:['c_std=c11','warning_level=2'])
gles_option=get_option('gles')
sdl=dependency('sdl2')
ttf=dependency('SDL2_ttf')
m=meson.get_compiler('c').find_library('m',required:false)
inc=include_directories('include')
img=dependency('SDL2_image',required:get_option('png'))
image_args=[]
image_deps=[]
if img.found()
  image_args += '-DPSO_HAVE_IMAGE=1'
  image_deps += img
endif
terminal_option=get_option('terminal')
vterm=dependency('vterm',required:terminal_option)
terminal_deps=[]
terminal_sources=['src/terminal_stub.c']
terminal_args=[]
if host_machine.system() == 'linux' and vterm.found()
  util=meson.get_compiler('c').find_library('util',required:true)
  terminal_sources=['src/terminal.c']
  terminal_deps += [vterm,util]
  terminal_args += '-DPSO_HAVE_TERMINAL=1'
endif
desktop_x11=dependency('x11',required:get_option('desktop_x11_alpha'))
native_window_args=[]
native_window_deps=[]
if desktop_x11.found()
  native_window_args=['-DPSO_NATIVE_X11_MOVE=1']
  native_window_deps=[desktop_x11]
endif
lib=both_libraries('psomenu',['src/core.c','src/render.c','src/widgets.c','src/control_icons.c','src/i18n.c','src/ui_navigation.c','src/ui_feedback.c','src/ui_settings.c','src/ui_window.c','src/native_window.c','src/theme_file.c','src/crt.c','src/layout.c','src/input.c','src/config.c','src/text.c','src/extra.c','src/image.c','src/filter.c','src/cyber.c']+terminal_sources,include_directories:inc,dependencies:[sdl,ttf,m]+image_deps+terminal_deps+native_window_deps,c_args:image_args+terminal_args+native_window_args,install:true,version:'1.0.0',soversion:'1')
pso_dep=declare_dependency(link_with:lib,include_directories:inc,dependencies:[sdl,ttf,m]+image_deps+terminal_deps+native_window_deps)
install_headers('include/psomenu.h','include/pso_crt.h','include/pso_gles.h','include/pso_retro_fx.h','include/pso_config.h','include/pso_input.h','include/pso_layout.h','include/pso_text.h','include/pso_extra.h','include/pso_image.h','include/pso_terminal.h','include/pso_cyber.h','include/pso_settings.h','include/pso_window.h','include/pso_native_window.h','include/pso_process.h','include/pso_theme_file.h','include/pso_ui.h','include/pso_ui_controls.h','include/pso_control_icons.h','include/pso_i18n.h','include/pso_ui_forms.h','include/pso_ui_navigation.h','include/pso_ui_content.h','include/pso_ui_feedback.h','include/pso_ui_data.h')
gles=dependency('glesv2',required:gles_option)
have_gles=gles.found()
gles_sources=['src/retro_settings.c']
if have_gles
  gles_sources += 'src/gles.c'
else
  gles_sources += 'src/gles_stub.c'
endif
desktop_xrender=dependency('xrender',required:get_option('desktop_x11_alpha'))
desktop_alpha_args=[]
desktop_alpha_deps=[]
if have_gles and desktop_x11.found() and desktop_xrender.found()
  desktop_alpha_args=['-DPSO_DESKTOP_X11_ALPHA']
  desktop_alpha_deps=[desktop_x11,desktop_xrender]
endif
gleslib=both_libraries('pso-gles',gles_sources+files('src/desktop_alpha.c'),include_directories:inc,dependencies:[sdl,gles,m]+desktop_alpha_deps,c_args:desktop_alpha_args,install:true,version:'1.0.0',soversion:'1')
demo=executable('pso-demo',['demo/main.c','demo/menu.c','demo/preset.c'],link_with:gleslib,dependencies:[pso_dep,gles],install:true)
gpu_info=executable('pso-gpu-info','tools/gpu_info.c',link_with:gleslib,dependencies:[pso_dep,gles],install:true)
benchmark=executable('pso-benchmark','tools/benchmark.c',dependencies:pso_dep,install:true)
minimal_example=executable('pso-minimal-example','examples/minimal.c',dependencies:pso_dep)
ui_scale_example=executable('pso-ui-scale-example','examples/ui_scale.c',dependencies:pso_dep)
settings_example=executable('pso-settings-example','examples/settings.c',dependencies:pso_dep)
tv_launcher=executable('pso-tv-launcher','examples/tv-launcher/main.c',link_with:gleslib,dependencies:[pso_dep,gles])
tv_foundations_test=executable('tv-foundations-test','tests/tv_foundations.c',dependencies:pso_dep)
test('tv-launcher-foundations',tv_foundations_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
test('tv-launcher-smoke',tv_launcher,args:['--smoke','--assets',meson.project_source_root()],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'],timeout:120)
tv_cards_test=executable('tv-cards-test','tests/tv_cards.c',dependencies:pso_dep)
test('tv-icon-cards',tv_cards_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
keyboard_placement_test=executable('keyboard-placement-test','tests/keyboard_placement.c',dependencies:pso_dep)
test('keyboard-placement',keyboard_placement_test)
tv_i18n_test=executable('tv-i18n-test','tests/tv_i18n.c',dependencies:pso_dep)
test('tv-i18n',tv_i18n_test,args:[meson.project_source_root()])
tv_settings_test=executable('tv-settings-test','tests/tv_settings.c')
test('tv-settings-registry',tv_settings_test,args:[join_paths(meson.project_source_root(),'assets','tv-apps','apps.conf'),meson.current_build_dir()])
install_subdir('assets/tv-apps',install_dir:join_paths(get_option('datadir'),'proto-pso-menu','assets'))
if have_gles
  executable('pso-desktop-alpha-example','examples/desktop_alpha.c',link_with:gleslib,dependencies:[pso_dep,gles])
endif
install_subdir('assets/tv-languages',install_dir:join_paths(get_option('datadir'),'proto-pso-menu','assets'))
if have_gles
  tv_xvfb=find_program('xvfb-run',required:false)
  if tv_xvfb.found()
    test('tv-launcher-gles-smoke',tv_xvfb,args:['-a',tv_launcher,'--gl-smoke','--assets',meson.project_source_root()],timeout:120)
    tv_alpha_test=executable('tv-desktop-alpha-test','tests/gles_desktop_alpha.c',link_with:gleslib,dependencies:[pso_dep,gles])
    test('tv-desktop-alpha',tv_xvfb,args:['-a',tv_alpha_test,join_paths(meson.project_source_root(),'shaders','zfast_crt_geo_alpha.glsl'),join_paths(meson.project_source_root(),'shaders','zfast_crt_geo_tuned_alpha.glsl')],timeout:120)
  endif
endif
legacy_example=executable('pso-legacy-overlay-example','examples/legacy_overlay.c',dependencies:pso_dep)
cyber_example=executable('pso-cyber-background-example','examples/cyber_background.c',dependencies:pso_dep)
gles_example=executable('pso-gles-example','examples/gles_presenter.c',link_with:gleslib,dependencies:[pso_dep,gles])
if have_gles
  gles_overlay_example=executable('pso-gles-overlay-example','examples/gles_overlay.c',link_with:gleslib,dependencies:[pso_dep,gles])
  gles_overlay_test=executable('gles-overlay-test','tests/gles_overlay.c',link_with:gleslib,dependencies:[pso_dep,gles])
  xvfb=find_program('xvfb-run',required:false)
  if xvfb.found()
    test('gles-transparent-overlay',xvfb,args:['-a',gles_overlay_test,join_paths(meson.project_source_root(),'shaders','zfast_crt_geo.glsl')])
    test('demo-gles-cyber-compositor',xvfb,args:['-a',demo,'--backend','gles','--gl-smoke'],timeout:120)
  endif
endif
configure_file(input:'assets/pso-demo-icon.png',output:'pso-demo-icon.png',copy:true)
install_data('assets/pso-demo-icon.png',install_dir:join_paths(get_option('datadir'),'proto-pso-menu','assets'))
configure_file(input:'assets/pso-glyph-demo-atlas.bmp',output:'pso-glyph-demo-atlas.bmp',copy:true)
install_data('assets/pso-glyph-demo-atlas.bmp',install_dir:join_paths(get_option('datadir'),'proto-pso-menu','assets'))
install_data('assets/fonts/Oxanium-Variable.ttf','assets/fonts/Rajdhani-Regular.ttf','assets/fonts/ShareTechMono-Regular.ttf','assets/fonts/Unifont-18.0.02.otf',
             'assets/fonts/OFL-Oxanium.txt','assets/fonts/OFL-Rajdhani.txt','assets/fonts/OFL-ShareTechMono.txt','assets/fonts/OFL-Unifont.txt','assets/fonts/SOURCES.md',
             install_dir:join_paths(get_option('datadir'),'proto-pso-menu','assets','fonts'))
filter_test=executable('filter-test','tests/filter.c',dependencies:pso_dep)
test('searchable-lists',filter_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
image_test=executable('image-test','tests/image.c',dependencies:pso_dep)
test('image-widgets',image_test,args:[join_paths(meson.current_source_dir(),'assets','pso-demo-icon.png')],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
install_data('presets/sweetspot.conf',install_dir:join_paths(get_option('datadir'),'proto-pso-menu','presets'))
install_data('themes/pso-cyan.theme','themes/azure.theme','themes/emerald.theme','themes/amber.theme','themes/violet.theme','themes/monochrome.theme','themes/silver.theme','themes/gold.theme','themes/crimson.theme','themes/cobalt.theme','themes/copper.theme','themes/ice.theme','themes/forest.theme','themes/matrix.theme','themes/mint.theme',install_dir:join_paths(get_option('datadir'),'proto-pso-menu','themes'))
install_data('shaders/zfast_crt_geo.glsl','shaders/zfast_crt_geo_tuned.glsl','shaders/zfast_crt_geo_terminal.glsl','shaders/zfast_crt_geo_alpha.glsl','shaders/zfast_crt_geo_tuned_alpha.glsl',install_dir:join_paths(get_option('datadir'),'proto-pso-menu','shaders'))
test('demo-smoke',demo,args:['--smoke'],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'],timeout:120)
foreach resolution : ['480p','720p','1440p']
  test('demo-smoke-'+resolution,demo,args:['--smoke','--resolution',resolution],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'],timeout:120)
endforeach
test('demo-smoke-ui-scale-200',demo,args:['--smoke','--ui-scale','200'],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'],timeout:120)
test('demo-smoke-font-oxanium',demo,args:['--smoke','--font','oxanium'],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software','PSO_MENU_ASSET_DIR='+meson.project_source_root()],timeout:120)
test('demo-smoke-font-rajdhani',demo,args:['--smoke','--font','rajdhani'],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software','PSO_MENU_ASSET_DIR='+meson.project_source_root()],timeout:120)
test('demo-smoke-font-share-tech-mono',demo,args:['--smoke','--font','share-tech-mono'],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software','PSO_MENU_ASSET_DIR='+meson.project_source_root()],timeout:120)
test('demo-smoke-ui-scale-50',demo,args:['--smoke','--ui-scale','50'],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'],timeout:120)
test('demo-smoke-ui-scale-150',demo,args:['--smoke','--ui-scale','150'],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'],timeout:120)
example_env=['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software','PSO_FONT=/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf']
test('minimal-integration-example',minimal_example,env:example_env)
test('ui-scale-integration-example',ui_scale_example,env:example_env)
test('settings-integration-example',settings_example,env:example_env)
test('legacy-overlay-example',legacy_example,env:example_env)
test('cyber-background-example',cyber_example,env:example_env)

crt_test=executable('crt-test','tests/crt.c',dependencies:pso_dep)
test('crt-postfx',crt_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])

layout_test=executable('layout-test','tests/layout.c',dependencies:pso_dep)
test('layout-material',layout_test)

input_test=executable('input-test','tests/input.c',dependencies:pso_dep)
test('input-adapter',input_test)

widgets_test=executable('widgets-test','tests/widgets.c',dependencies:pso_dep)
test('basic-widgets',widgets_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])

settings_test=executable('settings-test','tests/settings.c',dependencies:pso_dep)
test('settings-use-case',settings_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])

window_test=executable('window-test','tests/window.c',dependencies:pso_dep)
test('window-drag-resize',window_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
native_window_test=executable('native-window-test','tests/native_window.c',dependencies:pso_dep)
test('native-window-hit-test',native_window_test)
process_test=executable('process-lifecycle-test','tests/process_lifecycle.c',include_directories:inc)
test('process-lifecycle',process_test)

theme_file_test=executable('theme-file-test','tests/theme_file.c',dependencies:pso_dep)
test('theme-file-roundtrip',theme_file_test)

ui_scale_test=executable('ui-scale-test','tests/ui_scale.c',dependencies:pso_dep)
test('ui-scale',ui_scale_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])

demo_pacing_test=executable('demo-pacing-test','tests/demo_pacing.c')
test('demo-frame-pacing',demo_pacing_test)

extra_test=executable('extra-test','tests/extra.c',dependencies:pso_dep)
test('advanced-widgets',extra_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])

text_test=executable('text-test','tests/text.c',dependencies:pso_dep)
test('utf8-text-buffer',text_test)

retro_test=executable('retro-settings-test',['tests/retro_settings.c','src/retro_settings.c'],include_directories:inc)
test('retro-settings',retro_test)

config_test=executable('config-test','tests/config.c',dependencies:pso_dep)
test('configuration',config_test,args:[join_paths(meson.current_source_dir(),'presets','sweetspot.conf')])
cyber_test=executable('cyber-test','tests/cyber.c',dependencies:[m])
test('cyber-cell-timing',cyber_test)
cyber_component_test=executable('cyber-component-test','tests/cyber_component.c',dependencies:pso_dep)
test('cyber-component-cache',cyber_component_test,args:[join_paths(meson.current_source_dir(),'assets','fonts','Unifont-18.0.02.otf')],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
if terminal_sources[0] == 'src/terminal.c'
  terminal_test=executable('terminal-test','tests/terminal.c',dependencies:pso_dep)
  test('pty-terminal',terminal_test)
  terminal_render_test=executable('terminal-render-test','tests/terminal_render.c',dependencies:pso_dep)
  test('terminal-render-clipping',terminal_render_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
  demo_terminal_test=executable('demo-terminal-popup-test',['tests/demo_terminal_popup.c','demo/menu.c','demo/preset.c'],link_with:gleslib,dependencies:[pso_dep,gles])
  test('demo-terminal-popup',demo_terminal_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software','PSO_MENU_ASSET_DIR='+meson.project_source_root()])
endif
asset_check=find_program('sh')
test('frozen-visual-assets',asset_check,args:[join_paths(meson.current_source_dir(),'tests','check-assets.sh'),meson.current_source_dir()])
install_consumer=find_program('tests/install-consumer.sh')
test('installed-pkgconfig-consumer',install_consumer,
     args:[meson.current_build_dir(),meson.current_source_dir()],timeout:120,suite:['install'])

pkg=import('pkgconfig')
pkg.generate(lib,description:'Lightweight PSO-inspired SDL2 UI library',subdirs:'.',
             requires:['sdl2','SDL2_ttf'])
pkg.generate(gleslib,filebase:'pso-gles',description:'Optional PSO Menu GLES2 CRT presenter',subdirs:'.')

# 0984a: additive runtime; existing core and GLES packages are unchanged.
app_assets=join_paths(get_option('prefix'),get_option('datadir'),'proto-pso-menu')
applib=both_libraries('pso-app','src/app_runtime.c',include_directories:inc,
  link_with:gleslib,dependencies:pso_dep,
  c_args:['-DPSO_APP_ASSETS="'+app_assets+'"'],install:true,version:'1.0.0',soversion:'1')
app_dep=declare_dependency(link_with:applib,dependencies:pso_dep,include_directories:inc)
install_headers('include/pso_app.h')
pkg.generate(applib,filebase:'pso-app',description:'Standalone PSO application runtime',subdirs:'.',requires:['psomenu','pso-gles'])
app_example=executable('pso-app-example','examples/app_runtime.c',dependencies:app_dep,install:true)
test('app-runtime-smoke',app_example,args:['--smoke','--assets',meson.project_source_root()],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
if have_gles
  app_xvfb=find_program('xvfb-run',required:false)
  if app_xvfb.found()
    test('app-runtime-gles-smoke',app_xvfb,args:['-a',app_example,'--gl-smoke','--assets',meson.project_source_root()],timeout:120)
  endif
endif


install_subdir('assets/controls/kenney',install_dir:join_paths(get_option('datadir'),'proto-pso-menu','assets','controls'))

control_icons_test=executable('control-icons-test','tests/control_icons.c',dependencies:pso_dep)
test('control-icons',control_icons_test,env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])

# 0984b: extended lifecycle/resource API regression example.
app_services=executable('pso-app-services-example','examples/app_services.c',dependencies:app_dep,install:true)
test('app-services-smoke',app_services,args:['--smoke','--assets',meson.project_source_root()],env:['SDL_VIDEODRIVER=dummy','SDL_RENDER_DRIVER=software'])
if have_gles
  if app_xvfb.found()
    test('app-services-gles-smoke',app_xvfb,args:['-a',app_services,'--gl-smoke','--assets',meson.project_source_root()],timeout:120)
  endif
endif

# 0985a: portable PSO application packages.
pso_package_python = find_program('python3', required:false)
if pso_package_python.found()
  test('pso-package-format', pso_package_python,
    args:[files('tests/pso_package.py')[0],files('tools/pso-package')[0]],timeout:120)
  if host_machine.system() != 'windows'
    package_job_test=executable('package-job-test','tests/package_job.c')
    test('package-job-protocol',package_job_test,args:[files('tests/package_job_helper.py')[0]],timeout:30)
  endif
endif
install_data('tools/pso-package',install_dir:get_option('bindir'),install_mode:'rwxr-xr-x')
