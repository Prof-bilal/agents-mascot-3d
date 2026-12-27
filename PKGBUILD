pkgname=omarchy-mascot
pkgver=0.2.0
pkgrel=1
pkgdesc='Native Wayland desktop mascots for 20 AI agent CLIs with zero-token Arena battles, Story Mode, and CLI chat bar'
arch=('x86_64' 'aarch64')
url='https://github.com/Prof-bilal/agents-mascot-3d'
license=('MIT')
depends=('qt6-base' 'qt6-declarative' 'qt6-svg' 'layer-shell-qt' 'wayland' 'libvterm')
makedepends=('cmake' 'pkgconf')

build() {
    cmake -S "$startdir/omarchy-mascot" -B "$srcdir/build" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr
    cmake --build "$srcdir/build"
}

check() {
    QT_QPA_PLATFORM=offscreen ctest --test-dir "$srcdir/build" --output-on-failure
}

package() {
    DESTDIR="$pkgdir" cmake --install "$srcdir/build"
}
