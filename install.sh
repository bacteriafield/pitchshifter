#!/usr/bin/env bash
#
# PitchShifter installer for Linux and macOS (Windows: install.ps1).
# Installs the runtime dependencies and the release build from GitHub.
#
#   curl -fsSL https://raw.githubusercontent.com/bacteriafield/pitchshifter/main/install.sh | bash
#   curl -fsSL ... | PREFIX=$HOME/.local VERSION=v0.0.1 bash
#
set -euo pipefail

REPO="bacteriafield/pitchshifter"
PREFIX="${PREFIX:-/usr/local}"
VERSION="${VERSION:-latest}"
SUDO=""
[ "$(id -u)" -ne 0 ] && SUDO="sudo"

have() { command -v "$1" >/dev/null 2>&1; }

echo "==> Installing dependencies (PortAudio, Qt 6)"
case "$(uname -s)-$(uname -m)" in
Linux-x86_64)
    target=linux-x86_64
    if have apt-get; then
        $SUDO apt-get update
        $SUDO apt-get install -y curl libportaudio2 libqt6quickcontrols2-6 fonts-liberation \
            qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-templates \
            qml6-module-qtquick-layouts qml6-module-qtquick-window qml6-module-qtqml-workerscript
    elif have dnf; then
        $SUDO dnf install -y curl portaudio qt6-qtdeclarative
    elif have pacman; then
        $SUDO pacman -Sy --needed --noconfirm curl portaudio qt6-declarative
    elif have zypper; then
        $SUDO zypper install -y curl libportaudio2 qt6-declarative-imports
    else
        echo "Unknown package manager: install PortAudio and Qt 6 (Quick and its Controls) yourself." >&2
    fi
    ;;
Darwin-arm64)
    target=macos-arm64
    have brew || { echo "Homebrew is required: https://brew.sh" >&2; exit 1; }
    brew install portaudio qt
    ;;
*)
    echo "No release build for $(uname -s) $(uname -m). Build from source, see the README." >&2
    exit 1
    ;;
esac

if [ "$VERSION" = latest ]; then
    url="https://github.com/$REPO/releases/latest/download/pitchshifter-$target.tar.gz"
else
    url="https://github.com/$REPO/releases/download/$VERSION/pitchshifter-$target.tar.gz"
fi
echo "==> Downloading $url"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
curl -fL "$url" | tar -xz -C "$tmp" --strip-components=1

echo "==> Installing to $PREFIX"
mkdir -p "$PREFIX" 2>/dev/null || $SUDO mkdir -p "$PREFIX"
if [ -w "$PREFIX" ]; then
    cp -R "$tmp"/. "$PREFIX"/
else
    $SUDO cp -R "$tmp"/. "$PREFIX"/
fi

echo
echo "Done. Run: PitchShifter"
case ":$PATH:" in *":$PREFIX/bin:"*) ;; *) echo "Add $PREFIX/bin to your PATH." ;; esac
