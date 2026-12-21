# VR Menu -- GoldHEN plugin (.prx) for GTA V PS4 1.00
#
# Requirements (see scripts/setup.sh or README.md):
#   * clang + lld + llvm-ar   (apt install clang lld llvm)
#   * OpenOrbis PS4 Toolchain -> OO_PS4_TOOLCHAIN
#   * GoldHEN_Plugins_SDK     -> GOLDHEN_SDK (default: external/GoldHEN_Plugins_SDK)
#
# Build:  make
# Output: build/vr_menu.prx

TARGET   := vr_menu
BUILD    := build
OBJDIR   := $(BUILD)/obj

TOOLCHAIN ?= $(OO_PS4_TOOLCHAIN)
GOLDHEN_SDK ?= external/GoldHEN_Plugins_SDK

ifeq ($(TOOLCHAIN),)
$(error OO_PS4_TOOLCHAIN is not set -- run scripts/setup.sh first)
endif
ifeq ($(wildcard $(GOLDHEN_SDK)/include/GoldHEN.h),)
$(error GOLDHEN_SDK not found at '$(GOLDHEN_SDK)' -- run scripts/setup.sh first)
endif

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
CC  := clang
CCX := clang++
LD  := ld.lld
CDIR := linux
endif
ifeq ($(UNAME_S),Darwin)
CC  := /usr/local/opt/llvm/bin/clang
CCX := /usr/local/opt/llvm/bin/clang++
LD  := /usr/local/opt/llvm/bin/ld.lld
CDIR := macos
endif

SDK_SRCS  := $(wildcard $(GOLDHEN_SDK)/source/*.c)
OUR_SRCS  := $(wildcard src/*.cpp)
SDK_OBJS  := $(patsubst $(GOLDHEN_SDK)/source/%.c,$(OBJDIR)/sdk_%.o,$(SDK_SRCS))
OUR_OBJS  := $(patsubst src/%.cpp,$(OBJDIR)/%.o,$(OUR_SRCS))
CRT_OBJ   := $(OBJDIR)/crtprx.o

LIBS := -lSceLibcInternal -lkernel -lSceSysmodule

CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables \
          -D__USE_PRINTF__ -Wall -Wno-unused-parameter \
          -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include \
          -I$(GOLDHEN_SDK)/include -Isrc
CXXFLAGS := $(CFLAGS) -std=c++17 -isystem $(TOOLCHAIN)/include/c++/v1
# --export-dynamic is REQUIRED: GoldHEN's plugin_loader locates plugin_load,
# plugin_unload and g_pluginName with sceKernelDlsym (.dynsym). A plain -pie
# link keeps defined symbols only in .symtab, so Dlsym fails and the loader
# silently skips the plugin (no notification, no menu -- v1.2.0 bug).
LDFLAGS := -m elf_x86_64 -pie --export-dynamic --script $(TOOLCHAIN)/link.x -e _init \
           --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(LIBS)

TARGET_ELF := $(BUILD)/$(TARGET).elf
TARGET_OELF := $(BUILD)/$(TARGET).oelf
TARGET_PRX := $(BUILD)/$(TARGET).prx

all: $(TARGET_PRX)

$(TARGET_PRX): $(TARGET_OELF)
	cp -f $< $@

$(TARGET_OELF): $(TARGET_ELF)
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself -in=$(TARGET_ELF) -out=$(TARGET_OELF) \
		--lib=$(TARGET).prx --paid 0x3800000000000011

$(TARGET_ELF): $(OUR_OBJS) $(SDK_OBJS) $(CRT_OBJ)
	$(LD) $(CRT_OBJ) $(OUR_OBJS) $(SDK_OBJS) -o $@ $(LDFLAGS)

$(OBJDIR)/%.o: src/%.cpp
	@mkdir -p $(OBJDIR)
	$(CCX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/sdk_%.o: $(GOLDHEN_SDK)/source/%.c
	@mkdir -p $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(CRT_OBJ): $(GOLDHEN_SDK)/crt/crtprx.c
	@mkdir -p $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
