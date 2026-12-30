# Installing on NixOS

On NixOS you don't run `meson install`. The repo ships a flake with a package
and a NixOS module, `services.victus-control`. The module:

- installs the **Victus Control** app, with its menu entry and icon
- runs `victus-backend` as root under a systemd service, `victus-backend.service`
- loads the `hp_wmi` kernel module

## 1. Add the module

### With flakes

In your system `flake.nix`, add the input and the module:

```nix
{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    victus-control = {
      url = "github:canelaaa-sys/victus-control";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs = { nixpkgs, victus-control, ... }: {
    nixosConfigurations.my-laptop = nixpkgs.lib.nixosSystem {
      system = "x86_64-linux";
      modules = [
        ./configuration.nix
        victus-control.nixosModules.default
      ];
    };
  };
}
```

### Without flakes

In `configuration.nix`:

```nix
{ ... }:
let
  victus-control = builtins.fetchTarball "https://github.com/canelaaa-sys/victus-control/archive/main.tar.gz";
in
{
  imports = [ "${victus-control}/nix/module.nix" ];
}
```

## 2. Enable it

In `configuration.nix`:

```nix
services.victus-control.enable = true;
```

## 3. Rebuild

```bash
sudo nixos-rebuild switch          # add --flake .#my-laptop if you use flakes
```

## 4. Check it is running

```bash
systemctl status victus-backend
```

## 5. Open the app

Launch **Victus Control** from your app menu, or run:

```bash
victus-control
```

## Usage

The app has two tabs:

- **FAN**: shows the live RPM of both fans. The **Auto | Max** switch applies as
  soon as you click it. **Auto** speeds the fans up and down with temperature.
  **Max** runs both fans at full speed. On some Victus models the firmware puts
  Max back to Auto after about 2 minutes. If yours does, turn on
  **Advanced → Keep MAX on**, which re-applies Max every 60 seconds. Turning it
  off returns the fans to Auto.
- **Keyboard**: turns the backlight on or off and sets its RGB color. This tab
  only works on the Victus 16-s1000 (board 8C9C). See
  [README.md](README.md#hardware-support).

The app talks to the backend over `/tmp/victus_backend.sock`. If the app shows no
fan speeds, the backend isn't running: check `systemctl status victus-backend`.

## Managing the service

| Action | Command |
|---|---|
| Stop | `sudo systemctl stop victus-backend` |
| Start | `sudo systemctl start victus-backend` |
| Restart | `sudo systemctl restart victus-backend` |
| Disable | set `services.victus-control.enable = false;` and rebuild |

## Logs

```bash
journalctl -u victus-backend -f
```

## Try it without changing your system

To build the package without the module:

```bash
nix build github:canelaaa-sys/victus-control
sudo ./result/bin/victus-backend      # leave running
./result/bin/victus-control           # from another terminal
```

## Options

| Option | Default | Description |
|---|---|---|
| `services.victus-control.enable` | `false` | Install the app and run the backend service. |
| `services.victus-control.package` | this repo's package | The package to use. |

The flake also exports `overlays.default`, which adds `pkgs.victus-control`, and
`packages.x86_64-linux.default`.

## Board 8C9C (Victus 16-s1000)

That board also needs the
[betel-wmi-management](https://github.com/betelqeyza/betel-wmi-management)
kernel driver, which isn't packaged for Nix. On board 88FA (Victus 16-d0xxx) the
stock `hp_wmi` driver is enough.

## Uninstall

Remove `services.victus-control.enable = true;` and the module import (and the
flake input, if you added one), then run `sudo nixos-rebuild switch`.
