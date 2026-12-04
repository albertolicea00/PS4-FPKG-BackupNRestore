#!/usr/bin/env bash
# Build the PS4 (OpenOrbis) static libraries this app needs that the SDK does
# not ship: FreeType, SDL2_ttf and SQLite.
#
# Usage:
#   OO_PS4_TOOLCHAIN=/path/to/PS4Toolchain scripts/build-ps4-portlibs.sh [prefix]
#
# The prefix defaults to $HOME/ps4-portlibs. Pass it to make as PS4_PORTLIBS.
# Sources are downloaded once into $PREFIX/src and verified by SHA-256.
set -euo pipefail

: "${OO_PS4_TOOLCHAIN:?Set OO_PS4_TOOLCHAIN to the OpenOrbis SDK root (the directory containing link.x)}"
PREFIX="${1:-$HOME/ps4-portlibs}"
SRC="$PREFIX/src"
JOBS="${JOBS:-$(nproc)}"
T="$OO_PS4_TOOLCHAIN"

FREETYPE_VER=2.10.4
FREETYPE_URL="https://download.savannah.gnu.org/releases/freetype/freetype-${FREETYPE_VER}.tar.gz"
FREETYPE_SHA=5eab795ebb23ac77001cfb68b7d4d50b5d6c7469247b0b01b2c953269f658dac
SDL_TTF_VER=2.0.15
SDL_TTF_URL="https://github.com/libsdl-org/SDL_ttf/archive/refs/tags/release-${SDL_TTF_VER}.tar.gz"
SDL_TTF_SHA=02e887b560faf398cbd60f56ce0a1cbaf96012dd4ddaa455f8307cb4911c86cc
SQLITE_VER=3460100
SQLITE_URL="https://www.sqlite.org/2024/sqlite-amalgamation-${SQLITE_VER}.zip"
SQLITE_SHA=77823cb110929c2bcb0f5d48e4833b5c59a8a6e40cdea3936b99e199dbbe5784

CC="${PS4_CC:-clang}"
AR="${PS4_AR:-llvm-ar}"
CFLAGS="--target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -D_GNU_SOURCE \
  -isysroot $T -isystem $T/include"

for tool in "$CC" "$AR" curl unzip sha256sum tar; do
  command -v "$tool" >/dev/null || { echo "Missing host tool: $tool" >&2; exit 1; }
done
test -f "$T/link.x" || { echo "OO_PS4_TOOLCHAIN does not look like an OpenOrbis SDK: $T" >&2; exit 1; }

mkdir -p "$SRC" "$PREFIX/lib" "$PREFIX/include/SDL2"

fetch() { # url sha file
  local url=$1 sha=$2 out="$SRC/$3"
  if [ ! -f "$out" ]; then
    curl -fL --retry 3 -o "$out.part" "$url"
    mv "$out.part" "$out"
  fi
  local got; got=$(sha256sum "$out" | cut -d' ' -f1)
  if [ -z "$sha" ]; then echo "UNPINNED $3 sha256=$got" >&2; return; fi
  [ "$got" = "$sha" ] || {
    echo "Checksum mismatch for $out ($got); delete it and retry." >&2; exit 1; }
}

compile_lib() { # name out.a srcdir include-flags sources...
  local name=$1 out=$2 dir=$3 inc=$4; shift 4
  local obj="$SRC/build-$name"; rm -rf "$obj"; mkdir -p "$obj"
  local objs=()
  for f in "$@"; do
    local o="$obj/$(echo "$f" | tr '/' '_').o"
    # shellcheck disable=SC2086
    "$CC" $CFLAGS $inc -c "$dir/$f" -o "$o"
    objs+=("$o")
  done
  rm -f "$out"; "$AR" rcs "$out" "${objs[@]}"
}

# FreeType: the modules from the default ftmodule.h, without zlib/bzip2/png/brotli/harfbuzz.
fetch "$FREETYPE_URL" "$FREETYPE_SHA" freetype.tar.gz
rm -rf "$SRC/freetype-$FREETYPE_VER"; tar xzf "$SRC/freetype.tar.gz" -C "$SRC"
FT="$SRC/freetype-$FREETYPE_VER"
FT_SOURCES="src/base/ftsystem.c src/base/ftinit.c src/base/ftdebug.c src/base/ftbase.c
  src/base/ftbbox.c src/base/ftglyph.c src/base/ftbitmap.c src/base/ftmm.c src/base/ftstroke.c
  src/base/ftsynth.c src/base/fttype1.c src/base/ftfstype.c src/base/ftgasp.c src/base/ftcid.c
  src/base/ftpfr.c src/base/ftwinfnt.c src/base/ftpatent.c src/base/ftotval.c src/base/ftgxval.c
  src/autofit/autofit.c src/truetype/truetype.c src/type1/type1.c src/cff/cff.c src/cid/type1cid.c
  src/pfr/pfr.c src/type42/type42.c src/winfonts/winfnt.c src/pcf/pcf.c src/bdf/bdf.c
  src/sfnt/sfnt.c src/pshinter/pshinter.c src/raster/raster.c src/smooth/smooth.c
  src/psaux/psaux.c src/psnames/psnames.c src/gzip/ftgzip.c src/lzw/ftlzw.c"
# shellcheck disable=SC2086
compile_lib freetype "$PREFIX/lib/libfreetype.a" "$FT" \
  "-DFT2_BUILD_LIBRARY -I$FT/include" $FT_SOURCES
rm -rf "$PREFIX/include/freetype2"; mkdir -p "$PREFIX/include/freetype2"
cp -r "$FT/include/freetype" "$FT/include/ft2build.h" "$PREFIX/include/freetype2/"

# SDL2_ttf: a single translation unit against the SDK's SDL2 and the FreeType above.
fetch "$SDL_TTF_URL" "$SDL_TTF_SHA" sdl_ttf.tar.gz
rm -rf "$SRC/SDL_ttf-release-$SDL_TTF_VER"; tar xzf "$SRC/sdl_ttf.tar.gz" -C "$SRC"
TTF="$SRC/SDL_ttf-release-$SDL_TTF_VER"
compile_lib sdl2_ttf "$PREFIX/lib/libSDL2_ttf.a" "$TTF" \
  "-I$PREFIX/include/freetype2 -isystem $T/include/SDL2" SDL_ttf.c
cp "$TTF/SDL_ttf.h" "$PREFIX/include/SDL2/SDL_ttf.h"

# SQLite amalgamation, used by Itemzflow's libdumper to read addcont.db.
fetch "$SQLITE_URL" "$SQLITE_SHA" sqlite.zip
rm -rf "$SRC/sqlite-amalgamation-$SQLITE_VER"; unzip -q -o "$SRC/sqlite.zip" -d "$SRC"
SQ="$SRC/sqlite-amalgamation-$SQLITE_VER"
compile_lib sqlite "$PREFIX/lib/libsqlite3.a" "$SQ" \
  "-DSQLITE_THREADSAFE=1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_OMIT_WAL -DSQLITE_DEFAULT_MEMSTATUS=0 -DHAVE_USLEEP=1" sqlite3.c
cp "$SQ/sqlite3.h" "$PREFIX/include/sqlite3.h"

printf 'PS4 port libraries installed in %s\n' "$PREFIX"
printf 'Build with: make PS4_PORTLIBS=%s\n' "$PREFIX"
