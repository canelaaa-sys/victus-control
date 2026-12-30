# victus-control

> **This is a fork.** The original project is [betelqeyza/victus-control](https://github.com/betelqeyza/victus-control).
> All the application code is the original authors' work (see [Credits](#credits)). This fork only adds
> support for non-systemd init systems (runit/Void Linux, OpenRC), a NixOS flake and module, and [install tutorials for each init system](docs/README.md).
> These changes have been offered upstream in [betelqeyza/victus-control#5](https://github.com/betelqeyza/victus-control/pull/5).

**victus-control** is a software for HP Victus laptops with fan control and RGB keyboard settings.

## What this fork changes

- A `-Dinit_system=auto|systemd|runit|openrc|none` build option. `auto` detects your init system.
- A runit service (`/etc/sv/victus-backend`) for Void Linux and Artix-runit.
- An OpenRC init script (`/etc/init.d/victus-backend`) for Artix-openrc, Gentoo and Alpine.
- A simpler Fan tab: one **Auto | Max** switch that applies immediately (no separate Apply button), with hover explanations. The old "Force MAX (∞)" button is now **Advanced → Keep MAX on**.
- NixOS support: a flake with a package and a `services.victus-control` module. See [docs/nixos.md](docs/nixos.md).
- Service files and the desktop entry no longer hardcode `/usr/bin`, so any `--prefix` works.
- Step-by-step tutorials in [docs/](docs/README.md) for systemd, runit, OpenRC, NixOS and manual setups.
- Notes for the **Victus 16-d0xxx** (board 88FA): fan control works with the stock kernel `hp_wmi` driver, with no extra driver needed. Keyboard RGB is not supported on it.

## Driver requirements

- **Victus 16-s1000 (board 8C9C):** you need the original author's [betel-wmi-management](https://github.com/betelqeyza/betel-wmi-management) kernel driver for fans and RGB.
- **Victus 16-d0xxx (board 88FA):** do **not** install that driver. The stock `hp_wmi` driver in the Linux kernel already provides fan control.

Check your board with `cat /sys/class/dmi/id/board_name`.

## Features

- **Fan Control**: Monitor and control the fan speeds (auto and max).
- **RGB Keyboard Settings**: Change keyboard backlighting colors, brightness and toggle on/off.
- **Service Support**: Backend runs as a systemd, runit or OpenRC service.

## Requirements

- **Meson**: Required for building the project.
- **Ninja**: Used for the build process.
- **GTK4**: The frontend is developed using GTK4.
- **An init system**: systemd, runit or OpenRC to run the backend (or start it by hand).

## Installation

Step-by-step tutorials for each init system (systemd, runit/Void, OpenRC, NixOS, manual) are in [docs/](docs/README.md).

**On NixOS, skip steps 1–5** and follow [Installing on NixOS](#installing-on-nixos) instead.

### 1. Install Dependencies

Install the necessary dependencies:

For Arch-based systems:

```bash
sudo pacman -S meson ninja gtk4 systemd
```

For Debian/Ubuntu-based systems:

```bash
sudo apt-get install meson ninja-build libgtk-4-dev systemd
```

For Void Linux (runit, no systemd needed):

```bash
sudo xbps-install -S meson ninja gcc pkg-config gtk4-devel
```

### 2. Clone the Repository

```bash
git clone https://github.com/canelaaa-sys/victus-control
cd victus-control
```

### 3. Build 'n' install

```bash
meson setup build --prefix=/usr
ninja -C build
sudo ninja -C build install
```

The init system for the backend service is detected automatically. To choose it yourself, pass
`-Dinit_system=systemd|runit|openrc|none` to `meson setup`.

| init system | installed service file |
|---|---|
| systemd | `/etc/systemd/system/victus-backend.service` |
| runit (Void, Artix-runit) | `/etc/sv/victus-backend/` |
| OpenRC (Artix-openrc, Gentoo, Alpine) | `/etc/init.d/victus-backend` |
| none | nothing; start `/usr/bin/victus-backend` as root yourself |

### 4. Enable 'n' Start the Backend Service

```bash
sudo systemctl daemon-reload
sudo systemctl enable victus-backend.service
sudo systemctl start victus-backend.service
```

runit (Void Linux):

```bash
sudo ln -s /etc/sv/victus-backend /var/service/
sudo sv status victus-backend
```

The backend's logs go to syslog via `vlogger` (install and enable `socklog-void` to keep them).

OpenRC:

```bash
sudo rc-update add victus-backend default
sudo rc-service victus-backend start
```

### 5. Launch the Application

To launch the frontend application, search for "Victus Control" in your DE or run it directly from the terminal:

```bash
victus-control
```

## Installing on NixOS

The repo is a flake with a package and a NixOS module, `services.victus-control`.
The module installs the app, runs `victus-backend` as a systemd service and loads
the `hp_wmi` kernel module. You don't need meson or `ninja install`.

### With flakes

Add the input and the module to your system `flake.nix`:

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

Then enable it in `configuration.nix`:

```nix
services.victus-control.enable = true;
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
  services.victus-control.enable = true;
}
```

### Rebuild and run

```bash
sudo nixos-rebuild switch      # add --flake .#my-laptop if you use flakes
systemctl status victus-backend
victus-control
```

Logs: `journalctl -u victus-backend -f`. To try it without changing your system:

```bash
nix build github:canelaaa-sys/victus-control
sudo ./result/bin/victus-backend   # leave running
./result/bin/victus-control        # from another terminal
```

More detail (options, uninstall, board 8C9C notes) is in [docs/nixos.md](docs/nixos.md).

## Usage
With victus-control, you can:

- Monitor and control fan speeds (MAX and AUTO only!!)
- Change keyboard backlighting colors and toggle on/off.

## Contributing
I swear this is my first time writing a GTK application, I need help to fix the current problems.

If you'd like to contribute to the project, please follow these steps:

Fork the repository, make your changes, submit a pull request.

Any contribution is welcome!!

## License
This project is licensed under the GPL3 License. See the LICENSE file for more details.

## Credits

- **[betelqeyza](https://github.com/betelqeyza)** (formerly `lustryrose882`, commits as `lustyrose822`) is the original
  author of victus-control (backend and GTK4 frontend) and of the
  [betel-wmi-management](https://github.com/betelqeyza/betel-wmi-management) driver, and maintains
  [betelqeyza/victus-control](https://github.com/betelqeyza/victus-control).
- **[Apole-dev](https://github.com/Apole-dev)** (Eren) added the permanent MAX fan speed button with watchdog reset.
- **[canelaaa-sys](https://github.com/canelaaa-sys)** added the non-systemd init support (runit, OpenRC), the NixOS flake and module, and the install tutorials in this fork.

This fork is distributed under the same GPL-3.0 license as the original project.
