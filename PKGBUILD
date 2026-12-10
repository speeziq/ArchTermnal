# MIT License
#
# Copyright (c) Speeziq
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

pkgname=archtermnal-git
pkgver=0.1.0.r4.g5617d3f
pkgrel=1
pkgdesc="GTK 4 terminal emulator for Arch Linux"
arch=('x86_64')
url="https://github.com/speeziq/ArchTermnal"
license=('MIT')
depends=('gtk4' 'vte4')
makedepends=('cargo' 'git' 'glib2' 'pkgconf')
provides=('archtermnal')
conflicts=('archtermnal')
source=('archtermnal::git+https://github.com/speeziq/ArchTermnal.git#branch=main')
sha256sums=('SKIP')

pkgver() {
    cd "$srcdir/archtermnal"
    local version
    version=$(sed -n 's/^version = "\(.*\)"/\1/p' Cargo.toml | head -n1)
    printf '%s.r%s.g%s\n' \
        "$version" \
        "$(git rev-list --count HEAD)" \
        "$(git rev-parse --short HEAD)"
}

prepare() {
    cd "$srcdir/archtermnal"
    export CARGO_HOME="$srcdir/cargo-home"
    cargo fetch --locked
}

build() {
    cd "$srcdir/archtermnal"
    CARGO_HOME="$srcdir/cargo-home" cargo build --release --locked --offline
}

package() {
    cd "$srcdir/archtermnal"
    install -Dm755 target/release/archtermnal \
        "$pkgdir/usr/bin/archtermnal"
    install -Dm644 packaging/archtermnal.desktop \
        "$pkgdir/usr/share/applications/io.github.speeziq.archtermnal.desktop"
    install -Dm644 assets/archtermnal.svg \
        "$pkgdir/usr/share/icons/hicolor/scalable/apps/archtermnal.svg"
    install -Dm644 LICENSE \
        "$pkgdir/usr/share/licenses/$pkgname/LICENSE"
}
