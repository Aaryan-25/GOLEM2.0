# Lantern, Shadow Lantern's desktop (from Aaryan-25/lantern): lantern (the compositor) and lantern-menu (the sand menu, FATE, INFO).
project('lantern', 'c', version: '0.1.0', default_options: ['c_std=gnu11', 'warning_level=2', 'buildtype=release'])
add_project_arguments('-Wno-unused-parameter', '-Wno-format-truncation', '-Wno-missing-field-initializers', language: 'c')
m = meson.get_compiler('c').find_library('m')
protocols = dependency('wayland-protocols').get_variable('pkgdatadir')
scanner = find_program(dependency('wayland-scanner', native: true).get_variable('wayland_scanner'))
proto_h = custom_target('xdg-shell-protocol.h', input: protocols / 'stable/xdg-shell/xdg-shell.xml', output: 'xdg-shell-protocol.h',
  command: [scanner, 'server-header', '@INPUT@', '@OUTPUT@'])
executable('lantern-desktop', 'src/lantern.c', proto_h, dependencies: [dependency('wlroots-0.19'), dependency('wayland-server'), dependency('xkbcommon'), dependency('libinput')], install: true)
executable('lantern-menu', 'src/menu.c', 'src/conf.c', dependencies: [dependency('sdl3'), dependency('gl'), dependency('threads'), m], include_directories: include_directories('vendor'), install: true)
