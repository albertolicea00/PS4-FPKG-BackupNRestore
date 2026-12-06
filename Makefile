.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

include sce_sys/metadata.mk

BUILD := build
STAGE := $(BUILD)/package
DIST := dist
EBOOT := $(DIST)/eboot.bin
PACKAGE := $(DIST)/$(CONTENT_ID)-v$(VERSION).pkg
WINDOWS_EXPORT_DIR ?= /mnt/c/Users/albertolicea00/Downloads/PS4-FPKG-Backup-n-Restore

# Application sources shared by the PS4 and desktop builds.
SOURCES := src/main.cpp src/app.cpp src/ui.cpp src/pad.cpp src/catalog.cpp src/i18n.cpp \
	src/fs.cpp src/sfo.cpp src/pkgmeta.cpp src/platform.cpp src/storage.cpp src/settings.cpp \
	src/backup.cpp src/restore.cpp src/installer.cpp src/dump_adapter.cpp src/operations.cpp src/help_content.cpp \
	src/stb_image_impl.cpp
HEADERS := $(wildcard src/*.h src/upstream/*.hpp) third_party/stb/stb_image.h

# Itemzflow libdumper, vendored unmodified apart from third_party/itemzflow/patches.
DUMPER_DIR := third_party/itemzflow/libdumper
DUMPER_CPP := $(wildcard $(DUMPER_DIR)/source/*.cpp)
DUMPER_C := $(DUMPER_DIR)/source/ini.c
JB_DIR := third_party/itemzflow/jailbreak-prx
JB_PRX := $(BUILD)/jb/jb.prx

OBJECTS := $(patsubst src/%.cpp,$(BUILD)/ps4/%.o,$(SOURCES))
DUMPER_OBJECTS := $(patsubst $(DUMPER_DIR)/source/%.cpp,$(BUILD)/ps4/libdumper/%.o,$(DUMPER_CPP)) \
	$(BUILD)/ps4/libdumper/ini.o

ASSET_FILES := assets/font.ttf assets/OFL.txt assets/ATTRIBUTION.txt assets/dumper-lang.ini
LICENSES := LICENSE docs/DS4Health-MIT.txt THIRD_PARTY_NOTICES.md
PKG_FILES := eboot.bin sce_sys/param.sfo sce_sys/icon0.png \
	sce_sys/about/right.sprx sce_module/libc.prx sce_module/libSceFios2.prx \
	assets/font.ttf assets/OFL.txt assets/ATTRIBUTION.txt assets/dumper-lang.ini assets/jb.prx \
	assets/LICENSE assets/DS4Health-MIT.txt assets/THIRD_PARTY_NOTICES.md

TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
HOST_OS := $(shell uname -s)
ifeq ($(HOST_OS),Darwin)
PS4_BIN ?= $(TOOLCHAIN)/bin/macos
BREW_PREFIX ?= $(shell brew --prefix 2>/dev/null)
PS4_CC ?= $(if $(wildcard $(BREW_PREFIX)/opt/llvm/bin/clang),$(BREW_PREFIX)/opt/llvm/bin/clang,clang)
PS4_CXX ?= $(if $(wildcard $(BREW_PREFIX)/opt/llvm/bin/clang++),$(BREW_PREFIX)/opt/llvm/bin/clang++,clang++)
PS4_LD ?= $(if $(wildcard $(BREW_PREFIX)/opt/lld/bin/ld.lld),$(BREW_PREFIX)/opt/lld/bin/ld.lld,ld.lld)
else
PS4_BIN ?= $(TOOLCHAIN)/bin/linux
PS4_CC ?= clang
PS4_CXX ?= clang++
PS4_LD ?= ld.lld
endif

CREATE_FSELF ?= $(shell if test -x "$(PS4_BIN)/create-fself"; then printf '%s' "$(PS4_BIN)/create-fself"; else printf '%s' "$(PS4_BIN)/create-fself-macos"; fi)
CREATE_GP4 ?= $(PS4_BIN)/create-gp4
PKG_TOOL ?= $(PS4_BIN)/PkgTool.Core
# PkgTool.Core needs OpenSSL 1.1. Point LIBSSL11_DIR at a folder holding
# libssl.so.1.1 and libcrypto.so.1.1 when the host only has OpenSSL 3.
LIBSSL11_DIR ?= $(wildcard /opt/libssl1.1)
PKG_TOOL_ENV := DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 $(if $(LIBSSL11_DIR),LD_LIBRARY_PATH="$(LIBSSL11_DIR)")
PS4_PORTLIBS ?= $(HOME)/ps4-portlibs
PS4_TTF_LIBS ?= -lSDL2_ttf -lfreetype
SAMPLE := $(TOOLCHAIN)/samples/SDL2
RIGHT_SPRX ?= $(SAMPLE)/sce_sys/about/right.sprx
MODULE_DIR ?= $(SAMPLE)/sce_module

COMMON_CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -DAPP_VERSION=\"$(VERSION)\"
PS4_TARGET := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables
PS4_CXXFLAGS := $(COMMON_CXXFLAGS) $(PS4_TARGET) -DPS4_BUILD -DDS4_PS4 -D_GNU_SOURCE -isysroot "$(TOOLCHAIN)" \
	-isystem "$(TOOLCHAIN)/include/c++/v1" -isystem "$(PS4_PORTLIBS)/include" \
	-isystem "$(PS4_PORTLIBS)/include/SDL2" -isystem "$(TOOLCHAIN)/include" \
	-isystem "$(TOOLCHAIN)/include/SDL2"
# libdumper is built as upstream intends (ORBISDEV flags), with headers that map
# ORBISDEV includes onto OpenOrbis. Warnings are upstream's and silenced.
DUMPER_CXXFLAGS := -std=c++17 -O2 -w $(PS4_TARGET) -D_GNU_SOURCE -D__ORBIS__=1 -D_ORBIS_ -DNDEBUG -D_BSD_SOURCE \
	-isysroot "$(TOOLCHAIN)" -isystem "$(TOOLCHAIN)/include/c++/v1" -isystem "$(PS4_PORTLIBS)/include" \
	-isystem "$(TOOLCHAIN)/include" -Ithird_party/compat -I$(DUMPER_DIR)/include
DUMPER_CFLAGS := -O2 -w $(PS4_TARGET) -isysroot "$(TOOLCHAIN)" -isystem "$(TOOLCHAIN)/include" -I$(DUMPER_DIR)/include
PS4_LIBS := $(PS4_TTF_LIBS) -lSDL2 -lsqlite3 -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad \
	-lSceSysmodule -lSceSystemService -lSceLncUtil -lSceBgft -lSceAppInstUtil -lm -lc -lkernel

.PHONY: all eboot pkg export desktop test clean check-ps4 check-pkg check-desktop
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
	@test -f "$(TOOLCHAIN)/include/SDL2/SDL.h" || { printf 'Missing SDL2 headers in %s\n' "$(TOOLCHAIN)" >&2; exit 1; }
	@for lib in libSDL2_ttf.a libfreetype.a libsqlite3.a; do test -f "$(PS4_PORTLIBS)/lib/$$lib" || { \
		printf 'Missing %s in %s/lib. Run scripts/build-ps4-portlibs.sh %s\n' "$$lib" "$(PS4_PORTLIBS)" "$(PS4_PORTLIBS)" >&2; exit 1; }; done

check-pkg: check-ps4
	@test -x "$(PKG_TOOL)" && test -x "$(CREATE_GP4)" || { \
		printf '%s\n' 'Install OpenOrbis PkgTool.Core and create-gp4, or set PKG_TOOL and CREATE_GP4.' >&2; exit 1; }
	@test -f "$(RIGHT_SPRX)" && test -f "$(MODULE_DIR)/libc.prx" && test -f "$(MODULE_DIR)/libSceFios2.prx" || { \
		printf '%s\n' 'Missing OpenOrbis sample right.sprx or sce_module files; set RIGHT_SPRX and MODULE_DIR.' >&2; exit 1; }

$(BUILD)/ps4/%.o: src/%.cpp $(HEADERS) Makefile | check-ps4
	@mkdir -p "$(@D)"
	"$(PS4_CXX)" $(PS4_CXXFLAGS) -MMD -MP -c "$<" -o "$@"

$(BUILD)/ps4/libdumper/%.o: $(DUMPER_DIR)/source/%.cpp | check-ps4
	@mkdir -p "$(@D)"
	"$(PS4_CXX)" $(DUMPER_CXXFLAGS) -c "$<" -o "$@"

$(BUILD)/ps4/libdumper/ini.o: $(DUMPER_C) | check-ps4
	@mkdir -p "$(@D)"
	"$(PS4_CC)" $(DUMPER_CFLAGS) -c "$<" -o "$@"

-include $(OBJECTS:.o=.d)

# Itemzflow's jailbreak PRX, built from source with its upstream flags.
$(JB_PRX): $(JB_DIR)/src/multi-jb.c $(JB_DIR)/include/multi-jb.h | check-ps4
	@mkdir -p "$(BUILD)/jb"
	"$(PS4_CC)" $(PS4_TARGET) -c -w -Wno-error=implicit-function-declaration \
		-isysroot "$(TOOLCHAIN)" -isystem "$(TOOLCHAIN)/include" -I$(JB_DIR)/include \
		-o "$(BUILD)/jb/multi-jb.o" "$(JB_DIR)/src/multi-jb.c"
	"$(PS4_LD)" "$(BUILD)/jb/multi-jb.o" -o "$(BUILD)/jb/jb.elf" -m elf_x86_64 -pie --script "$(TOOLCHAIN)/link.x" \
		--eh-frame-hdr --allow-multiple-definition -L"$(TOOLCHAIN)/lib" -lc -lc++ -lkernel "$(TOOLCHAIN)/lib/crtlib.o"
	cd "$(BUILD)/jb" && "$(abspath $(CREATE_FSELF))" -in=jb.elf -out=jb.oelf --lib=jb.prx --paid 0x3800000000000011

$(EBOOT): $(OBJECTS) $(DUMPER_OBJECTS) | check-ps4
	@mkdir -p "$(@D)"
	"$(PS4_LD)" -m elf_x86_64 -pie --script "$(TOOLCHAIN)/link.x" --eh-frame-hdr \
		-L"$(PS4_PORTLIBS)/lib" -L"$(TOOLCHAIN)/lib" -o "$(BUILD)/ps4/PS4-FPKG-Backup-Restore.elf" \
		$(OBJECTS) $(DUMPER_OBJECTS) "$(TOOLCHAIN)/lib/crt1.o" $(PS4_LIBS)
	"$(CREATE_FSELF)" -in="$(BUILD)/ps4/PS4-FPKG-Backup-Restore.elf" \
		-out="$(BUILD)/ps4/PS4-FPKG-Backup-Restore.oelf" --eboot "$@" --paid 0x3800000000000011

$(STAGE)/sce_sys/param.sfo: sce_sys/metadata.mk Makefile | check-pkg
	@mkdir -p "$(@D)"
	@rm -f "$@"
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_new "$@"
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" APP_VER --type Utf8 --maxsize 8 --value "$(VERSION)"
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" CATEGORY --type Utf8 --maxsize 4 --value gd
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" CONTENT_ID --type Utf8 --maxsize 48 --value "$(CONTENT_ID)"
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" TITLE --type Utf8 --maxsize 128 --value "$(TITLE)"
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" TITLE_ID --type Utf8 --maxsize 12 --value "$(TITLE_ID)"
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" sfo_setentry "$@" VERSION --type Utf8 --maxsize 8 --value "$(VERSION)"

$(PACKAGE): $(EBOOT) $(JB_PRX) $(STAGE)/sce_sys/param.sfo sce_sys/icon0.png $(ASSET_FILES) $(LICENSES) | check-pkg
	@rm -rf "$(STAGE)/assets" "$(STAGE)/sce_module" "$(STAGE)/sce_sys/about"
	@mkdir -p "$(STAGE)/sce_sys/about" "$(STAGE)/sce_module" "$(STAGE)/assets"
	cp "$(EBOOT)" "$(STAGE)/eboot.bin"
	cp sce_sys/icon0.png "$(STAGE)/sce_sys/icon0.png"
	cp $(ASSET_FILES) $(LICENSES) "$(JB_PRX)" "$(STAGE)/assets/"
	cp "$(RIGHT_SPRX)" "$(STAGE)/sce_sys/about/right.sprx"
	cp "$(MODULE_DIR)/libc.prx" "$(MODULE_DIR)/libSceFios2.prx" "$(STAGE)/sce_module/"
	cd "$(STAGE)" && "$(abspath $(CREATE_GP4))" -out PS4-FPKG-Backup-Restore.gp4 --content-id="$(CONTENT_ID)" --files "$(PKG_FILES)"
	rm -f "$(STAGE)/$(CONTENT_ID).pkg"
	$(PKG_TOOL_ENV) "$(PKG_TOOL)" pkg_build "$(STAGE)/PS4-FPKG-Backup-Restore.gp4" "$(STAGE)"
	@mkdir -p "$(@D)"
	mv "$(STAGE)/$(CONTENT_ID).pkg" "$@"

# ---------------------------------------------------------------- Desktop ---

check-desktop:
	@pkg-config --exists 'sdl2 >= 2.0.18' SDL2_ttf || { \
		printf '%s\n' 'Install desktop SDL2 (2.0.18 or newer), SDL2_ttf, and pkg-config.' >&2; exit 1; }

desktop: $(BUILD)/fpkg-manager
$(BUILD)/fpkg-manager: $(SOURCES) $(HEADERS) Makefile | check-desktop
	@mkdir -p "$(@D)"
	$(CXX) $(COMMON_CXXFLAGS) $$(pkg-config --cflags sdl2 SDL2_ttf) $(SOURCES) \
		-o "$@" $$(pkg-config --libs sdl2 SDL2_ttf) -pthread

# Host unit tests for the platform-independent logic (no SDL required).
TEST_SOURCES := tests/unit_tests.cpp src/fs.cpp src/sfo.cpp src/pkgmeta.cpp src/backup.cpp src/restore.cpp \
	src/catalog.cpp src/platform.cpp src/storage.cpp src/settings.cpp src/i18n.cpp
test: $(BUILD)/unit-tests
	"$(BUILD)/unit-tests"
$(BUILD)/unit-tests: $(TEST_SOURCES) $(HEADERS) Makefile
	@mkdir -p "$(@D)"
	$(CXX) $(COMMON_CXXFLAGS) -Isrc $(TEST_SOURCES) -o "$@"

clean:
	rm -rf "$(BUILD)"
	rm -f "$(EBOOT)" "$(DIST)/$(CONTENT_ID)"*.pkg
