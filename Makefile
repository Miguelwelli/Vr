# Cuphead cheat menu plugin (PRX) - GoldHEN
# Build recipe mirrors GoldHEN_Plugins_Repository/force_30_fps.
# Requires: OO_PS4_TOOLCHAIN and GOLDHEN_SDK env vars (set by CI or locally).

DEBUG_FLAGS = -D__FINAL__=1
LOG_TYPE    = -D__USE_PRINTF__
BUILD_TYPE  = _final

ifeq ($(DEBUG),1)
	DEBUG_FLAGS = -D__FINAL__=0
	BUILD_TYPE  = _debug
endif

TYPE        := $(BUILD_TYPE)
FINAL       := $(DEBUG_FLAGS)
OUTPUT_PRX  := cuphead_prx
BUILD_FOLDER := build
TARGET      := $(BUILD_FOLDER)/$(OUTPUT_PRX)$(TYPE).prx
TARGET_ELF  := $(BUILD_FOLDER)/$(OUTPUT_PRX)$(TYPE).elf

# Libraries linked into the ELF. Pad functions are NOT linked: they are
# resolved at runtime with sys_dynlib_dlsym after plugin_load preloads
# libScePad.sprx, so the PRX has no hard dependency on libScePad at load.
LIBS := -lSceLibcInternal -lSceVideoOut -lGoldHEN_Hook -lkernel -lSceSysmodule

EXTRAFLAGS := $(DEBUG_FLAGS) $(LOG_TYPE) -fcolor-diagnostics -Wall

# Root vars
TOOLCHAIN     := $(OO_PS4_TOOLCHAIN)
GH_SDK        := $(GOLDHEN_SDK)
PROJDIR       := source
INTDIR        := build/obj
COMMON_DIR    := common

# Source files
CFILES := $(wildcard $(PROJDIR)/*.c) $(wildcard $(COMMON_DIR)/*.c)
OBJS   := $(addprefix $(INTDIR)/, $(notdir $(CFILES:.c=.o)))

# Final C flags
# --export-dynamic e OBRIGATORIO: o plugin_loader do GoldHEN resolve
# plugin_load/plugin_unload/g_pluginName via sceKernelDlsym (.dynsym).
# Sem isso os simbolos ficam so no .symtab, o Dlsym falha e o loader
# ignora o plugin em silencio (bug confirmado em console).
CFLAGS   := $(FINAL) --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -c $(EXTRAFLAGS) \
            -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include \
            -I$(GH_SDK)/include -I$(PROJDIR) -I$(COMMON_DIR)
LDFLAGS  := -m elf_x86_64 -pie --export-dynamic --script $(TOOLCHAIN)/link.x -e _init --eh-frame-hdr \
            -L$(TOOLCHAIN)/lib -L$(GH_SDK) $(LIBS)

# Toolchain binaries (Linux CI runner)
CC  := clang
LD  := ld.lld
CDIR := linux

vpath %.c $(PROJDIR) $(COMMON_DIR)

$(TARGET): $(OBJS)
	@mkdir -p $(BUILD_FOLDER)
	$(LD) $(GH_SDK)/build/crtprx.o $(OBJS) -o $(TARGET_ELF) $(LDFLAGS)
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself -in=$(TARGET_ELF) -out=$(TARGET_ELF).oelf --lib=$(TARGET) --paid 0x3800000000000011

$(INTDIR)/%.o: %.c
	@mkdir -p $(INTDIR)
	$(CC) $(CFLAGS) -o $@ $<

build-info:
	$(shell echo "#define GIT_COMMIT \"$(shell git rev-parse HEAD 2>/dev/null || echo unknown)\"" > $(COMMON_DIR)/git_ver.h)
	$(shell echo "#define GIT_VER \"$(shell git branch --show-current 2>/dev/null || echo unknown)\"" >> $(COMMON_DIR)/git_ver.h)
	$(shell echo "#define GIT_NUM $(shell git rev-list HEAD --count 2>/dev/null || echo 0)" >> $(COMMON_DIR)/git_ver.h)
	$(shell echo "#define BUILD_DATE \"$(shell date '+%b %d %Y @ %T')\"" >> $(COMMON_DIR)/git_ver.h)

.PHONY: all clean build-info
.DEFAULT_GOAL := all

all: build-info $(TARGET)

clean:
	rm -rf $(BUILD_FOLDER) $(COMMON_DIR)/git_ver.h
