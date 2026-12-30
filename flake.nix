{
  description = "Fan and keyboard RGB control for HP Victus laptops";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      packages = forAllSystems (pkgs: {
        victus-control = pkgs.callPackage ./nix/package.nix { };
        default = self.packages.${pkgs.stdenv.hostPlatform.system}.victus-control;
      });

      overlays.default = final: prev: {
        victus-control = final.callPackage ./nix/package.nix { };
      };

      nixosModules.victus-control =
        { pkgs, ... }:
        {
          imports = [ ./nix/module.nix ];
          services.victus-control.package =
            nixpkgs.lib.mkDefault self.packages.${pkgs.stdenv.hostPlatform.system}.victus-control;
        };
      nixosModules.default = self.nixosModules.victus-control;

      checks = forAllSystems (pkgs: {
        package = self.packages.${pkgs.stdenv.hostPlatform.system}.victus-control;
        # Evaluates the module inside a minimal NixOS system and builds its unit file.
        module =
          (nixpkgs.lib.nixosSystem {
            system = pkgs.stdenv.hostPlatform.system;
            modules = [
              self.nixosModules.default
              {
                services.victus-control.enable = true;
                boot.loader.grub.enable = false;
                fileSystems."/" = {
                  device = "/dev/null";
                  fsType = "ext4";
                };
                system.stateVersion = "25.11";
              }
            ];
          }).config.systemd.units."victus-backend.service".unit;
      });
    };
}
