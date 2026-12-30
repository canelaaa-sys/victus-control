{
  config,
  lib,
  pkgs,
  ...
}:

let
  cfg = config.services.victus-control;
in
{
  options.services.victus-control = {
    enable = lib.mkEnableOption "victus-control, fan and keyboard RGB control for HP Victus laptops";

    package = lib.mkOption {
      type = lib.types.package;
      default = pkgs.callPackage ./package.nix { };
      defaultText = lib.literalExpression "pkgs.callPackage ./package.nix { }";
      description = "The victus-control package to use.";
    };
  };

  config = lib.mkIf cfg.enable {
    # The backend reads and writes /sys/devices/platform/hp-wmi.
    boot.kernelModules = [ "hp_wmi" ];

    # Puts the GTK app, its .desktop entry and its icon on the system.
    environment.systemPackages = [ cfg.package ];

    systemd.services.victus-backend = {
      description = "Victus Control Backend Service";
      wantedBy = [ "multi-user.target" ];
      after = [ "systemd-modules-load.service" ];
      serviceConfig = {
        ExecStart = lib.getExe' cfg.package "victus-backend";
        Restart = "always";
        # The app talks to the backend over /tmp/victus_backend.sock, so the
        # service must share the real /tmp: don't turn on PrivateTmp here.
        PrivateTmp = false;
      };
    };
  };
}
