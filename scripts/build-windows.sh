#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build/windows}"
PACKAGE_DIR="${PACKAGE_DIR:-$ROOT_DIR/dist/windows}"

if [[ "${MSYSTEM:-}" != UCRT64 ]]; then
	echo "Run this script from the MSYS2 UCRT64 terminal." >&2
	exit 1
fi
if [[ -z "${MINGW_PREFIX:-}" || ! -d "$MINGW_PREFIX/bin" ]]; then
	echo "The MSYS2 UCRT64 prefix is unavailable; start the UCRT64 terminal and retry." >&2
	exit 1
fi

for command in cmake ninja pkg-config zip; do
	if ! command -v "$command" >/dev/null 2>&1; then
		printf 'Required command is missing: %s\n' "$command" >&2
		exit 1
	fi
done

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX="$PACKAGE_DIR"
cmake --build "$BUILD_DIR" --parallel
cmake --install "$BUILD_DIR"

IMAGEMAGICK_PACKAGE=""
for package in Magick++ Magick++-7.Q16HDRI Magick++-7.Q16 Magick++-6.Q16; do
	if pkg-config --exists "$package"; then
		IMAGEMAGICK_PACKAGE="$package"
		break
	fi
done
if [[ -z "$IMAGEMAGICK_PACKAGE" ]]; then
	echo "Could not find the installed ImageMagick++ pkg-config package." >&2
	exit 1
fi

IMAGEMAGICK_LIB_DIR="$(pkg-config --variable=libdir "$IMAGEMAGICK_PACKAGE")"
IMAGEMAGICK_MODULES="$(find "$IMAGEMAGICK_LIB_DIR" -maxdepth 1 -type d \
	-name 'ImageMagick-*' -print -quit)"
if [[ -z "$IMAGEMAGICK_MODULES" ]]; then
	echo "Could not locate ImageMagick runtime modules under $IMAGEMAGICK_LIB_DIR." >&2
	exit 1
fi

mkdir -p "$PACKAGE_DIR/ImageMagick/modules" "$PACKAGE_DIR/ImageMagick/config"
cp -a "$IMAGEMAGICK_MODULES"/modules-*/. "$PACKAGE_DIR/ImageMagick/modules/"
cp -a "$IMAGEMAGICK_MODULES"/config-*/. "$PACKAGE_DIR/ImageMagick/config/"
if [[ -d "$MINGW_PREFIX/etc/ImageMagick-7" ]]; then
	cp -a "$MINGW_PREFIX/etc/ImageMagick-7" "$PACKAGE_DIR/ImageMagick/etc"
fi

shopt -s nullglob
RUNTIME_DLLS=("$MINGW_PREFIX"/bin/*.dll)
if ((${#RUNTIME_DLLS[@]} == 0)); then
	echo "No UCRT64 runtime DLLs found in $MINGW_PREFIX/bin." >&2
	exit 1
fi
cp -u "${RUNTIME_DLLS[@]}" "$PACKAGE_DIR/"
if [[ -d "$MINGW_PREFIX/share/licenses" ]]; then
	mkdir -p "$PACKAGE_DIR/licenses"
	cp -a "$MINGW_PREFIX/share/licenses" "$PACKAGE_DIR/licenses/msys2"
fi

PACKAGE_PARENT="$(cd -- "$(dirname -- "$PACKAGE_DIR")" && pwd)"
PACKAGE_NAME="$(basename -- "$PACKAGE_DIR")"
ZIP_PATH="$PACKAGE_PARENT/$PACKAGE_NAME.zip"
(
	cd -- "$PACKAGE_DIR"
	zip -qr "$ZIP_PATH" .
)

printf 'Windows package created at: %s\n' "$PACKAGE_DIR"
printf 'Windows archive created at: %s\n' "$ZIP_PATH"
