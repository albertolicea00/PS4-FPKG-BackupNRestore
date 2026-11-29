.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

include sce_sys/metadata.mk

BUILD := build
STAGE := $(BUILD)/package
DIST := dist
EBOOT := $(DIST)/eboot.bin
SOURCES := src/main.cpp src/app.cpp src/ui.cpp src/pad.cpp src/catalog.cpp src/i18n.cpp
OBJECTS := $(patsubst src/%.cpp,$(BUILD)/ps4/%.o,$(SOURCES))
PACKAGE := $(DIST)/$(CONTENT_ID)-v$(VERSION).pkg
FONT := assets/font.ttf
LICENSES := assets/OFL.txt assets/ATTRIBUTION.txt LICENSE docs/DS4Health-MIT.txt
WINDOWS_EXPORT_DIR ?= /mnt/c/Users/albertolicea00/Downloads/PS4-FPKG-Backup-n-Restore
PKG_FILES := eboot.bin sce_sys/param.sfo sce_sys/icon0.png \
	sce_sys/about/right.sprx sce_module/libc.prx sce_module/libSceFios2.prx \
	assets/font.ttf assets/OFL.txt assets/ATTRIBUTION.txt \
	assets/LICENSE assets/DS4Health-MIT.txt

TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
HOST_OS := $(shell uname -s)
ifeq ($(HOST_OS),Darwin)
PS4_BIN ?= $(TOOLCHAIN)/bin/macos
BREW_PREFIX ?= $(shell brew --prefix 2>/dev/null)
PS4_CXX ?= $(if $(wildcard $(BREW_PREFIX)/opt/llvm/bin/clang++),$(BREW_PREFIX)/opt/llvm/bin/clang++,clang++)
PS4_LD ?= $(if $(wildcard $(BREW_PREFIX)/opt/lld/bin/ld.lld),$(BREW_PREFIX)/opt/lld/bin/ld.lld,ld.lld)
else
PS4_BIN ?= $(TOOLCHAIN)/bin/linux
PS4_CXX ?= clang++
PS4_LD ?= ld.lld
endif

CREATE_FSELF ?= $(shell if test -x "$(PS4_BIN)/create-fself"; then printf '%s' "$(PS4_BIN)/create-fself"; else printf '%s' "$(PS4_BIN)/create-fself-macos"; fi)
CREATE_GP4 ?= $(PS4_BIN)/create-gp4
PKG_TOOL ?= $(PS4_BIN)/PkgTool.Core
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT ?= 1
PS4_PORTLIBS ?= $(TOOLCHAIN)
PS4_TTF_LIBS ?= -lSDL2_ttf -lfreetype -lpng -lbz2 -lz
SAMPLE := $(TOOLCHAIN)/samples/SDL2
RIGHT_SPRX ?= $(SAMPLE)/sce_sys/about/right.sprx
MODULE_DIR ?= $(SAMPLE)/sce_module

COMMON_CXXFLAGS := -std=c++17 -O2 -Wall -Wextra
PS4_CXXFLAGS := $(COMMON_CXXFLAGS) --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables \
	-DPS4_BUILD -DDS4_PS4 -D_GNU_SOURCE -isysroot "$(TOOLCHAIN)" \
	-isystem "$(TOOLCHAIN)/include/c++/v1" -isystem "$(PS4_PORTLIBS)/include" \
	-isystem "$(PS4_PORTLIBS)/include/SDL2" -isystem "$(TOOLCHAIN)/include" \
	-isystem "$(TOOLCHAIN)/include/SDL2"
PS4_LIBS := $(PS4_TTF_LIBS) -lSDL2 -lc++ -lSceUserService -lSceVideoOut \
	-lSceAudioOut -lScePad -lSceSysmodule -lm -lc -lkernel

.PHONY: all eboot pkg export desktop clean check-ps4 check-pkg check-desktop
all: $(EBOOT) $(PACKAGE)
eboot: $(EBOOT)
pkg: $(PACKAGE)

export: $(PACKAGE)
	@mkdir -p "$(WINDOWS_EXPORT_DIR)"
	cp "$(PACKAGE)" "$(WINDOWS_EXPORT_DIR)/"
	@printf 'Exported package to %s\n' "$(WINDOWS_EXPORT_DIR)"

check-ps4:
	@test -n "$(TOOLCHAIN)" && test -f "$(TOOLCHAIN)/link.x" || { \
		printf '%s\n' 'Set OO_PS4_TOOLCHAIN to the OpenOrbis SDK directory containing link.x.' >&2; exit 1; }
	@test -f "$(TOOLCHAIN)/lib/crt1.o" || { printf 'Missing PS4 startup object: %s/lib/crt1.o\n' "$(TOOLCHAIN)" >&2; exit 1; }
	@command -v "$(PS4_CXX)" >/dev/null && command -v "$(PS4_LD)" >/dev/null || { \
		printf '%s\n' 'Install LLVM clang++ and lld, or set PS4_CXX and PS4_LD.' >&2; exit 1; }
	@test -x "$(CREATE_FSELF)" || { printf 'Missing create-fself at %s\n' "$(CREATE_FSELF)" >&2; exit 1; }
	@test -f "$(PS4_PORTLIBS)/include/SDL2/SDL.h" || test -f "$(PS4_PORTLIBS)/include/SDL.h" || \
		test -f "$(TOOLCHAIN)/include/SDL2/SDL.h" || test -f "$(TOOLCHAIN)/include/SDL.h" || { \
		printf 'Missing PS4 SDL2 headers under %s/include or %s/include\n' "$(PS4_PORTLIBS)" "$(TOOLCHAIN)" >&2; exit 1; }
	@test -f "$(PS4_PORTLIBS)/include/SDL2/SDL_ttf.h" || test -f "$(PS4_PORTLIBS)/include/SDL_ttf.h" || \
		test -f "$(TOOLCHAIN)/include/SDL2/SDL_ttf.h" || test -f "$(TOOLCHAIN)/include/SDL_ttf.h" || { \
		printf 'Install PS4 SDL2_ttf/FreeType and set PS4_PORTLIBS. Current prefix: %s\n' "$(PS4_PORTLIBS)" >&2; exit 1; }
	@test -f "$(PS4_PORTLIBS)/lib/libSDL2.a" || test -f "$(TOOLCHAIN)/lib/libSDL2.a" || { \
		printf 'Missing libSDL2.a under %s/lib or %s/lib\n' "$(PS4_PORTLIBS)" "$(TOOLCHAIN)" >&2; exit 1; }
	@test -f "$(PS4_PORTLIBS)/lib/libSDL2_ttf.a" || test -f "$(TOOLCHAIN)/lib/libSDL2_ttf.a" || { \
		printf 'Missing libSDL2_ttf.a under %s/lib or %s/lib\n' "$(PS4_PORTLIBS)" "$(TOOLCHAIN)" >&2; exit 1; }
	@test -f "$(PS4_PORTLIBS)/lib/libfreetype.a" || test -f "$(TOOLCHAIN)/lib/libfreetype.a" || { \
		printf 'Missing libfreetype.a under %s/lib or %s/lib\n' "$(PS4_PORTLIBS)" "$(TOOLCHAIN)" >&2; exit 1; }

check-pkg: check-ps4
	@test -x "$(PKG_TOOL)" && test -x "$(CREATE_GP4)" || { \
		printf '%s\n' 'Install OpenOrbis PkgTool.Core and create-gp4, or set PKG_TOOL and CREATE_GP4.' >&2; exit 1; }
	@test -f "$(RIGHT_SPRX)" && test -f "$(MODULE_DIR)/libc.prx" && test -f "$(MODULE_DIR)/libSceFios2.prx" || { \
		printf '%s\n' 'Missing OpenOrbis sample right.sprx or sce_module files; set RIGHT_SPRX and MODULE_DIR.' >&2; exit 1; }

$(BUILD)/ps4/%.o: src/%.cpp src/app.h src/catalog.h src/i18n.h src/pad.h src/ui.h src/log.h src/upstream/itemzflow_sfo.hpp Makefile | check-ps4
	@mkdir -p "$(@D)"
	"$(PS4_CXX)" $(PS4_CXXFLAGS) -MMD -MP -c "$<" -o "$@"

-include $(OBJECTS:.o=.d)

$(EBOOT): $(OBJECTS) | check-ps4
	@mkdir -p "$(@D)"
	"$(PS4_LD)" -m elf_x86_64 -pie --script "$(TOOLCHAIN)/link.x" --eh-frame-hdr \
		-L"$(PS4_PORTLIBS)/lib" -L"$(TOOLCHAIN)/lib" -o "$(BUILD)/ps4/PS4-FPKG-Backup-Restore.elf" \
		$(OBJECTS) "$(TOOLCHAIN)/lib/crt1.o" $(PS4_LIBS)
	"$(CREATE_FSELF)" -in="$(BUILD)/ps4/PS4-FPKG-Backup-Restore.elf" \
		-out="$(BUILD)/ps4/PS4-FPKG-Backup-Restore.oelf" --eboot "$@" --paid 0x3800000000000011

$(STAGE)/sce_sys/param.sfo: sce_sys/metadata.mk Makefile | check-pkg
	@mkdir -p "$(@D)"
	@rm -f "$@"
	"$(PKG_TOOL)" sfo_new "$@"
	"$(PKG_TOOL)" sfo_setentry "$@" APP_TYPE --type Integer --maxsize 4 --value 1
	"$(PKG_TOOL)" sfo_setentry "$@" APP_VER --type Utf8 --maxsize 8 --value "$(VERSION)"
	"$(PKG_TOOL)" sfo_setentry "$@" ATTRIBUTE --type Integer --maxsize 4 --value 0
	"$(PKG_TOOL)" sfo_setentry "$@" CATEGORY --type Utf8 --maxsize 4 --value gd
	"$(PKG_TOOL)" sfo_setentry "$@" CONTENT_ID --type Utf8 --maxsize 48 --value "$(CONTENT_ID)"
	"$(PKG_TOOL)" sfo_setentry "$@" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	"$(PKG_TOOL)" sfo_setentry "$@" SYSTEM_VER --type Integer --maxsize 4 --value 0
	"$(PKG_TOOL)" sfo_setentry "$@" TITLE --type Utf8 --maxsize 128 --value "$(TITLE)"
	"$(PKG_TOOL)" sfo_setentry "$@" TITLE_ID --type Utf8 --maxsize 12 --value "$(TITLE_ID)"
	"$(PKG_TOOL)" sfo_setentry "$@" VERSION --type Utf8 --maxsize 8 --value "$(VERSION)"

$(PACKAGE): $(EBOOT) $(STAGE)/sce_sys/param.sfo sce_sys/icon0.png assets/app-icon.png $(FONT) $(LICENSES) | check-pkg
	@mkdir -p "$(STAGE)/sce_sys/about" "$(STAGE)/sce_module" "$(STAGE)/assets"
	cp "$(EBOOT)" "$(STAGE)/eboot.bin"
	cp sce_sys/icon0.png "$(STAGE)/sce_sys/icon0.png"
	cp $(FONT) $(LICENSES) "$(STAGE)/assets/"
	cp "$(RIGHT_SPRX)" "$(STAGE)/sce_sys/about/right.sprx"
	cp "$(MODULE_DIR)/libc.prx" "$(MODULE_DIR)/libSceFios2.prx" "$(STAGE)/sce_module/"
	cd "$(STAGE)" && "$(CREATE_GP4)" -out PS4-FPKG-Backup-Restore.gp4 --content-id="$(CONTENT_ID)" --files "$(PKG_FILES)"
	rm -f "$(STAGE)/$(CONTENT_ID).pkg"
	"$(PKG_TOOL)" pkg_build "$(STAGE)/PS4-FPKG-Backup-Restore.gp4" "$(STAGE)"
	@mkdir -p "$(@D)"
	mv "$(STAGE)/$(CONTENT_ID).pkg" "$@"

check-desktop:
	@pkg-config --exists 'sdl2 >= 2.0.18' SDL2_ttf || { \
		printf '%s\n' 'Install desktop SDL2 (2.0.18 or newer), SDL2_ttf, and pkg-config.' >&2; exit 1; }

desktop: $(BUILD)/fpkg-manager
$(BUILD)/fpkg-manager: $(SOURCES) src/app.h src/catalog.h src/i18n.h src/pad.h src/ui.h src/log.h src/upstream/itemzflow_sfo.hpp Makefile | check-desktop
	@mkdir -p "$(@D)"
	$(CXX) $(COMMON_CXXFLAGS) $$(pkg-config --cflags sdl2 SDL2_ttf) $(SOURCES) \
		-o "$@" $$(pkg-config --libs sdl2 SDL2_ttf)

clean:
	rm -rf "$(BUILD)"
	rm -f "$(EBOOT)" "$(DIST)/$(CONTENT_ID)"*.pkg
