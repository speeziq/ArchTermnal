# ArchTermnal

<p align="center">
  <img src="assets/banner.svg" alt="ArchTermnal terminal emulator banner" width="100%">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Rust-000000?style=for-the-badge&logo=rust&logoColor=white" alt="Rust">
  <img src="https://img.shields.io/badge/C-A8B9CC?style=for-the-badge&logo=c&logoColor=black" alt="C">
  <img src="https://img.shields.io/badge/GTK-4A86CF?style=for-the-badge&logo=gtk&logoColor=white" alt="GTK 4">
  <img src="https://img.shields.io/badge/Arch_Linux-1793D1?style=for-the-badge&logo=archlinux&logoColor=white" alt="Arch Linux">
</p>

<p align="center">
  <img src="assets/archtermnal.svg" alt="ArchTermnal application icon" width="96">
</p>

ArchTermnal is a GTK 4 terminal emulator for Arch Linux. The interface and
terminal integration are written in C with GTK 4 and VTE; Rust loads and checks
the user configuration and starts the native application.

## What it does

- Opens interactive shell sessions in tabs using VTE
- Opens new tabs in the active tab's working directory
- Closes a tab automatically when its shell exits
- Confirms before closing the window while a foreground command is running
- Shows the current shell, working directory, and number of sessions
- Switches tabs with keyboard shortcuts or by tab number
- Searches terminal output and supports next/previous matches
- Provides right-click Copy, Paste, Select All, and Find actions
- Supports clickable terminal links, scrollback, and font zoom
- Switches between Midnight Dark (`#1c1c1f`) and Light themes
- Adds a Bash or Fish prompt only to ArchTermnal sessions
- Installs a desktop launcher and a scalable application icon

The interface is currently English. Shell configuration files are not changed.

## How the application works

### Startup and configuration

1. `src/main.rs` calls `Config::load()` and reports configuration errors before
   starting the interface.
2. `src/config.rs` looks for
   `$XDG_CONFIG_HOME/archtermnal/config`, then
   `~/.config/archtermnal/config`.
3. Rust validates settings and passes a small C-compatible configuration
   structure to `archterm_ui_run()` through the FFI boundary.
4. GTK creates the application window and installs the theme, actions, and
   first terminal tab. Theme changes are written back to the config file while
   preserving its other settings.

Invalid, unknown, or out-of-range settings are reported with the config path
and line number instead of being silently ignored.

### Native build

`build.rs` checks for `vte-2.91-gtk4` with `pkg-config`, compiles the SVG and
icon theme paths into a GLib resource, then compiles the C UI modules and links
them into the Rust executable. The resource embedding lets the About dialog
and running application find the icon even when launched from the source
directory.

### Terminal sessions

Each tab owns a VTE terminal. ArchTermnal starts the shell from `$SHELL`, or
`/bin/bash` if that variable is unset:

- Bash uses a temporary rc file that sources the user's `.bashrc`, then applies
  the ArchTermnal prompt and directory colors. The temporary file is removed
  when the application exits.
- Fish receives prompt initialization for that process only.
- Other shells start directly without custom prompt initialization.

The current directory is read from VTE's terminal properties; it is not guessed
from the prompt text. A new tab inherits that directory. When a shell exits,
its tab closes; exiting the last shell closes the application.
Before closing the main window, ArchTermnal checks whether a foreground command
is running in any tab and asks for confirmation before terminating it.

### Actions and themes

`native/actions.c` registers keyboard actions, clipboard operations, search,
font zoom, and theme switching. Search input is escaped before it becomes a
regular expression. `native/terminal.c` configures VTE colors and the terminal
context menu. `native/ui.c` defines the GTK layout and the two theme styles.

The Help menu lists the shortcuts. About shows the app version, Speeziq's
developer credit, GitHub link, and Discord username.

## Requirements

On Arch Linux:

```sh
sudo pacman -S --needed base-devel rust pkgconf gtk4 vte4
```

`glib-compile-resources` is supplied by GLib. Cargo downloads the small `cc`
and `pkg-config` Rust build dependencies on the first build.

## Build and run from source

```sh
cargo build --release
cargo run --release
```

The installed executable also supports:

```sh
archtermnal --help
archtermnal --version
```

## Install and uninstall

The scripts build as the current user, then install or remove the executable,
desktop entry, and icon. The default prefix is `/usr/local`; system installs
request administrator privileges through `sudo`:

```sh
bash install.sh
archtermnal
bash uninstall.sh
```

Use the same prefix for removal as for installation. For example, to install
under `/usr`:

```sh
PREFIX=/usr bash install.sh
PREFIX=/usr bash uninstall.sh
```

For a per-user installation that does not need administrator privileges:

```sh
PREFIX="$HOME/.local" bash install.sh
PREFIX="$HOME/.local" bash uninstall.sh
```

The Makefile also provides `build`, `install`, and `uninstall` targets. Use
`DESTDIR=/path/to/stage` with the install target to stage package files without
changing the host system. Installation updates the desktop and icon caches
when their system tools and theme files are available.

## Arch package

The [PKGBUILD](PKGBUILD) tracks the GitHub `main` branch as a VCS package. From
the project directory, build and install it with:

```sh
makepkg -si
```

Before submitting the recipe to AUR, generate its metadata with
`makepkg --printsrcinfo > .SRCINFO` and upload both files. After publication,
users can install it with `yay -S archtermnal-git`.

## Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+Shift+T` | Open a new tab |
| `Ctrl+Shift+W` | Close the current tab |
| `Ctrl+Shift+F` | Search terminal output |
| `Ctrl+PageUp` / `Ctrl+PageDown` | Previous / next tab |
| `Alt+1`–`Alt+8` | Select tab 1–8 |
| `Alt+9` | Select the last tab |
| `Ctrl+Shift+C` | Copy selected text |
| `Ctrl+Shift+V` | Paste |
| `Ctrl+Shift+A` | Select all terminal text |
| `Ctrl+=` / `Ctrl+Keypad+` | Increase font size |
| `Ctrl+-` | Decrease font size |
| `Ctrl+0` | Reset font zoom |

## Configuration

Create `~/.config/archtermnal/config`:

```ini
font_family = "JetBrains Mono"
font_size = 10
scrollback_lines = 20000
theme = dark
```

`font_size` accepts values from 6 to 48 points. `scrollback_lines` accepts
100–1,000,000 lines. `theme` accepts `dark` or `light`. Switching themes from
the title bar immediately saves the new value and keeps the other settings
intact.

## Project layout

- `src/main.rs`: Rust startup and C FFI
- `src/config.rs`: config lookup, parsing, validation, and tests
- `build.rs`: dependency checks, GResource generation, and C compilation
- `native/ui.c`: window, tabs, status bar, application icon, and theme CSS
- `native/terminal.c`: VTE setup, shell startup, prompt, and terminal colors
- `native/actions.c`: actions, shortcuts, search, clipboard, and theme toggle
- `native/dialogs.c`: Help and About dialogs
- `native/archtermnal.h`, `native/app.h`: C interfaces and app state
- `assets/archtermnal.svg`: application icon artwork
- `assets/banner.svg`: project banner using the application icon
- `archtermnal.gresource.xml`: embedded icon resources
- `packaging/archtermnal.desktop`: desktop launcher metadata
- `PKGBUILD`: Arch Linux package recipe
- `Makefile`, `install.sh`, `uninstall.sh`: build, installation, and removal

## License

ArchTermnal is distributed under the MIT License; see [LICENSE](LICENSE).

## Developer

- GitHub: [speeziq](https://github.com/speeziq)
- Discord: `speeziq`



https://github.com/user-attachments/assets/1e292743-5dca-4acf-84df-3a485856c74e


