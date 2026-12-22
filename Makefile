# GTAV Menu 1.05 - GoldHEN PRX (PS4 13.52)
#
# Build PS4 (requer OpenOrbis PS4 Toolchain + GoldHEN_Plugins_SDK):
#   git clone https://github.com/GoldHEN/GoldHEN_Plugins_SDK external/GoldHEN_Plugins_SDK
#   export OO_PS4_TOOLCHAIN=/caminho/PS4Toolchain
#   make -C external/GoldHEN_Plugins_SDK PRINTF=1
#   make            -> build/gtav_menu105.prx
#
# Teste de host (PC, sem toolchain):
#   make host-test

TOOLCHAIN ?= $(OO_PS4_TOOLCHAIN)
SDK       ?= $(CURDIR)/external/GoldHEN_Plugins_SDK

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
  CDIR := macos
else
  CDIR := linux
endif

CC         := clang
CXX        := clang++
LD         := ld.lld

BUILD_DIR  := build
OBJ_DIR    := $(BUILD_DIR)/obj
TARGET     := gtav_menu105
OUT_ELF    := $(BUILD_DIR)/$(TARGET).elf
OUT_OELF   := $(BUILD_DIR)/$(TARGET).oelf
OUT_PRX    := $(BUILD_DIR)/$(TARGET).prx

SRCS := $(wildcard src/*.cpp src/*/*.cpp)
OBJS := $(patsubst src/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))

COMMON_FLAGS := \
	--target=x86_64-pc-freebsd12-elf \
	-fPIC \
	-funwind-tables \
	-O2 \
	-Wall \
	-Wextra \
	-Wno-unused-parameter \
	-D__ORBIS__ \
	-isysroot $(TOOLCHAIN) \
	-isystem $(TOOLCHAIN)/include \
	-isystem $(TOOLCHAIN)/include/c++/v1 \
	-I$(SDK)/include \
	-Isrc

CXXFLAGS := $(COMMON_FLAGS) -std=c++17 -fno-exceptions -fno-rtti
CFLAGS   := $(COMMON_FLAGS) -std=c11

# --export-dynamic e OBRIGATORIO: o plugin_loader do GoldHEN localiza
# plugin_load/plugin_unload/g_pluginName via sceKernelDlsym (.dynsym).
# Sem isso os simbolos definidos ficam so no .symtab, o Dlsym falha e o
# loader ignora o plugin em silencio (bug confirmado em console).
LDFLAGS := \
	-m elf_x86_64 \
	-pie \
	--export-dynamic \
	--script $(TOOLCHAIN)/link.x \
	-e _init \
	--eh-frame-hdr \
	-L$(TOOLCHAIN)/lib \
	-L$(SDK) \
	-lSceLibcInternal \
	-lGoldHEN_Hook \
	-lkernel \
	-lSceSysmodule

.PHONY: all clean check-env host-test

all: check-env $(OUT_PRX)

check-env:
	@test -n "$(TOOLCHAIN)" || (echo "ERRO: OO_PS4_TOOLCHAIN nao definido." && exit 1)
	@test -d "$(TOOLCHAIN)/include" || (echo "ERRO: toolchain nao encontrada em $(TOOLCHAIN)" && exit 1)
	@test -d "$(SDK)/include" || (echo "ERRO: GoldHEN_Plugins_SDK nao encontrado em $(SDK). Clone-o para external/." && exit 1)
	@test -f "$(SDK)/libGoldHEN_Hook.a" || (echo "ERRO: rode antes: make -C $(SDK) PRINTF=1" && exit 1)
	@test -f "$(SDK)/build/crtprx.o" || (echo "ERRO: crtprx.o do SDK nao encontrado; rode make -C $(SDK) PRINTF=1" && exit 1)

$(OBJ_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUT_ELF): $(OBJS)
	$(LD) $(SDK)/build/crtprx.o $(OBJS) -o $@ $(LDFLAGS)

$(OUT_PRX): $(OUT_ELF)
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself -in=$(OUT_ELF) -out=$(OUT_OELF) --lib=$(OUT_PRX) --paid 0x3800000000000011
	@echo "[+] Build concluido: $(OUT_PRX)"

# ---- testes no PC (g++), sem OpenOrbis ----
host-test:
	@mkdir -p $(BUILD_DIR)
	g++ -std=c++17 -O1 -Wall -Wextra -Isrc \
		tests/host_tests.cpp src/core/scanner.cpp src/core/native_table.cpp \
		src/core/elf_segments.cpp src/natives/invoker.cpp src/menu/menu_logic.cpp \
		-o $(BUILD_DIR)/host_tests
	./$(BUILD_DIR)/host_tests

clean:
	rm -rf $(BUILD_DIR)
