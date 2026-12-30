executable('victus-backend',
  sources: ['src/main.cpp'],
  install: true,
  install_dir: get_option('bindir'))

fs = import('fs')
init_system = get_option('init_system')

if init_system == 'auto'
  if fs.is_dir('/run/systemd/system')
    init_system = 'systemd'
  elif fs.exists('/usr/bin/runsvdir') or fs.exists('/sbin/runsvdir') or fs.is_dir('/etc/runit')
    init_system = 'runit'
  elif fs.exists('/sbin/openrc-run') or fs.exists('/usr/bin/openrc-run')
    init_system = 'openrc'
  else
    init_system = 'none'
  endif
endif

sysconfdir = get_option('prefix') / get_option('sysconfdir')

# Service files point at the real install location (/usr/bin, /usr/local/bin, a Nix store path, ...)
init_conf = configuration_data()
init_conf.set('BINDIR', get_option('prefix') / get_option('bindir'))

if init_system == 'systemd'
  configure_file(input: 'init/victus-backend.service.in',
    output: 'victus-backend.service',
    configuration: init_conf,
    install_dir: sysconfdir / 'systemd' / 'system')
elif init_system == 'runit'
  configure_file(input: 'init/runit/run.in',
    output: 'run',
    configuration: init_conf,
    install_dir: sysconfdir / 'sv' / 'victus-backend',
    install_mode: 'rwxr-xr-x')
  install_data('init/runit/log/run',
    install_dir: sysconfdir / 'sv' / 'victus-backend' / 'log',
    install_mode: 'rwxr-xr-x')
elif init_system == 'openrc'
  # Not named 'victus-backend' in the build dir: that is the daemon binary's name.
  openrc_script = configure_file(input: 'init/openrc/victus-backend.in',
    output: 'victus-backend.openrc',
    configuration: init_conf)
  install_data(openrc_script,
    rename: 'victus-backend',
    install_dir: sysconfdir / 'init.d',
    install_mode: 'rwxr-xr-x')
endif

message('victus-backend service files: ' + init_system)
