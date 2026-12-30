{
  lib,
  stdenv,
  meson,
  ninja,
  pkg-config,
  gtk4,
  wrapGAppsHook4,
}:

stdenv.mkDerivation {
  pname = "victus-control";
  version = "1.0";

  src = lib.cleanSourceWith {
    src = ../.;
    filter = path: type: !(lib.hasSuffix ".nix" path) && baseNameOf path != "flake.lock";
  };

  nativeBuildInputs = [
    meson
    ninja
    pkg-config
    wrapGAppsHook4
  ];

  buildInputs = [ gtk4 ];

  # NixOS writes the systemd unit itself (see nix/module.nix), so don't install one.
  mesonFlags = [ "-Dinit_system=none" ];

  # Only the GTK app needs the GApps wrapper; the backend is a plain root daemon.
  dontWrapGApps = true;
  postFixup = ''
    wrapGApp $out/bin/victus-control
  '';

  meta = {
    description = "Fan and keyboard RGB control for HP Victus laptops";
    homepage = "https://github.com/canelaaa-sys/victus-control";
    license = lib.licenses.gpl3Only;
    platforms = lib.platforms.linux;
    mainProgram = "victus-control";
  };
}
