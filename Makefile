PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
DATADIR ?= $(PREFIX)/share
DESTDIR ?=

APP_ID = io.github.speeziq.archtermnal
BINARY = $(DESTDIR)$(BINDIR)/archtermnal
DESKTOP = $(DESTDIR)$(DATADIR)/applications/$(APP_ID).desktop
ICON_THEME_DIR = $(DESTDIR)$(DATADIR)/icons/hicolor
ICON = $(ICON_THEME_DIR)/scalable/apps/archtermnal.svg
APPLICATION_DIR = $(DESTDIR)$(DATADIR)/applications

.PHONY: build install uninstall

build:
	cargo build --release

install:
	@test -x target/release/archtermnal || { echo "Build first with: cargo build --release" >&2; exit 1; }
	install -Dm755 target/release/archtermnal "$(BINARY)"
	install -Dm644 packaging/archtermnal.desktop "$(DESKTOP)"
	install -Dm644 assets/archtermnal.svg "$(ICON)"
	@if [ -z "$(DESTDIR)" ] && command -v gtk-update-icon-cache >/dev/null 2>&1 && [ -f "$(ICON_THEME_DIR)/index.theme" ]; then gtk-update-icon-cache -f -t "$(ICON_THEME_DIR)"; fi
	@if [ -z "$(DESTDIR)" ] && command -v update-desktop-database >/dev/null 2>&1; then update-desktop-database "$(APPLICATION_DIR)"; fi

uninstall:
	rm -f "$(BINARY)" "$(DESKTOP)" "$(ICON)"
	@if [ -z "$(DESTDIR)" ] && command -v gtk-update-icon-cache >/dev/null 2>&1 && [ -f "$(ICON_THEME_DIR)/index.theme" ]; then gtk-update-icon-cache -f -t "$(ICON_THEME_DIR)"; fi
	@if [ -z "$(DESTDIR)" ] && command -v update-desktop-database >/dev/null 2>&1; then update-desktop-database "$(APPLICATION_DIR)"; fi
