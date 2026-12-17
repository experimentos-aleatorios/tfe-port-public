# Native 32-bit ILP32 (-m32) Linux SDL2 port build for The Fifth Element (PC, 1998).
#
# Compiles upstream decompilation TUs directly from ../tfe-decomp-public/src/
# (override via UPSTREAM_DIR=...) and extracts PC.EXE section blobs from
# GAME_DIR=/path/to/game into m32/build/gen/ (never committed).
#
# Usage:
#   GAME_DIR=/path/to/game make -j$(nproc)
#   GAME_DIR=/path/to/game make smoke
#   GAME_DIR=/path/to/game make debug -j$(nproc)
#   make clean

SHELL := /bin/bash
.DEFAULT_GOAL := all
CC    := gcc
CXX   := g++
AR    := ar

UPSTREAM_DIR ?= $(shell \
	for d in ../tfe-decomp-public ../tfe-decomp-2; do \
		if [ -d "$$d/src" ]; then realpath "$$d"; exit 0; fi; \
	done)

ifeq ($(filter clean help,$(MAKECMDGOALS)),)
ifeq ($(UPSTREAM_DIR),)
$(error Could not locate ../tfe-decomp-public/src; clone tfe-decomp-public alongside this repo or pass UPSTREAM_DIR=/path/to/tfe-decomp-public)
endif
GAME_DIR ?= $(if $(wildcard $(UPSTREAM_DIR)/game/PC.EXE),$(UPSTREAM_DIR)/game,)
ifeq ($(wildcard $(GAME_DIR)/PC.EXE $(GAME_DIR)/pc.exe),)
$(error Could not locate PC.EXE; pass GAME_DIR=/path/to/your/game/directory)
endif
endif

UP_SRC      := $(UPSTREAM_DIR)/src
GEN_DIR     := m32/build/gen
MANIFEST_MK := $(GEN_DIR)/tfe_manifest.mk

ifeq ($(SAN),1)
BUILD_DIR    := m32/build/san
BIN          := m32/build/tfe_san
OPT_FLAGS    := -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer
UP_SAN_FLAGS := -fno-sanitize=alignment
SAN_LD       := -fsanitize=address,undefined
else ifeq ($(DEBUG),1)
BUILD_DIR    := m32/build/dbg
BIN          := m32/build/tfe_dbg
OPT_FLAGS    := -O1 -g -fno-omit-frame-pointer
UP_SAN_FLAGS :=
SAN_LD       :=
else
BUILD_DIR    := m32/build
BIN          := $(BUILD_DIR)/tfe
OPT_FLAGS    := -O2
UP_SAN_FLAGS :=
SAN_LD       :=
endif

MSVC_DEFS := \
	-D__fastcall="__attribute__((fastcall))" \
	-D__cdecl="__attribute__((cdecl))" \
	-D__stdcall="__attribute__((stdcall))" \
	-D__thiscall="__attribute__((thiscall))" \
	-D__inline=inline \
	-D'__declspec(x)=' \
	-D'__int64=long long' \
	-D__int32=int \
	-D__int16=short \
	-D__int8=char

COMMON_M32  := -m32 -fno-pic -fno-pie -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks -MMD -MP
UP_CFLAGS   := $(COMMON_M32) $(OPT_FLAGS) $(UP_SAN_FLAGS) -fno-stack-protector -Wno-unknown-pragmas -Im32/compat/include -idirafter $(UP_SRC) $(MSVC_DEFS)
UP_CXXFLAGS := $(COMMON_M32) $(OPT_FLAGS) $(UP_SAN_FLAGS) -fno-stack-protector -nostdinc++ -fno-exceptions -fno-rtti -fpermissive -Wno-narrowing -Wno-unknown-pragmas -Im32/compat/include $(MSVC_DEFS)
PORT_CFLAGS := $(COMMON_M32) $(OPT_FLAGS) -std=c11 -Wall -Wextra -Werror -Iinclude -Im32/compat/include

SDL_CFLAGS  := -I/usr/include/SDL2 -idirafter /usr/include/x86_64-linux-gnu -D_REENTRANT
SDL_LIBS    := /usr/lib/i386-linux-gnu/libSDL2-2.0.so.0 -Wl,-rpath,/usr/lib/i386-linux-gnu
LDFLAGS     := -m32 -no-pie -rdynamic $(SAN_LD)

ifeq ($(filter clean help,$(MAKECMDGOALS)),)
$(MANIFEST_MK): m32/tools/extract_data.py m32/tools/peimg_lite.py
	@mkdir -p $(GEN_DIR)
	python3 m32/tools/extract_data.py --upstream "$(UPSTREAM_DIR)" --game-dir "$(GAME_DIR)" --out-dir "$(GEN_DIR)"
-include $(MANIFEST_MK)
endif

ACTIVE_RELS   := $(UP_ALL_RELS)
GAME_C_RELS   := $(filter-out $(UP_CPP_RELS),$(ACTIVE_RELS))
GAME_CPP_RELS := $(filter $(UP_CPP_RELS),$(ACTIVE_RELS))
GAME_OBJS     := $(patsubst %,$(BUILD_DIR)/obj/game/%.o,$(GAME_C_RELS)) \
                 $(patsubst %,$(BUILD_DIR)/obj/game/%.o,$(GAME_CPP_RELS))

SEM_SRCS      := $(sort $(wildcard m32/semantic/*.c))
SEM_OBJS      := $(patsubst m32/semantic/%.c,$(BUILD_DIR)/obj/sem/%.o,$(SEM_SRCS))

COMPAT_SRCS   := $(sort $(wildcard m32/compat/*.c))
COMPAT_OBJS   := $(patsubst m32/compat/%.c,$(BUILD_DIR)/obj/compat/%.o,$(COMPAT_SRCS))

DATA_NAMES    := tfe_rdata_seg tfe_data_bss_seg tfe_sec3_seg tfe_rsrc_seg
DATA_OBJS     := $(patsubst %,$(BUILD_DIR)/obj/data/%.o,$(DATA_NAMES))

HAL_OBJS      := $(BUILD_DIR)/obj/hal/hal_sdl2.o $(BUILD_DIR)/obj/hal/hal_ddraw.o \
                 $(BUILD_DIR)/obj/hal/hal_audio.o $(BUILD_DIR)/obj/hal/hal_video.o

GAME_LIB      := $(BUILD_DIR)/libtfe_game_m32.a
OBJLIST       := $(BUILD_DIR)/objs.list
SYM_LD        := $(BUILD_DIR)/sym_aliases_m32.ld
TRAMP_S       := $(BUILD_DIR)/libc_trampolines_m32.S
TRAMP_O       := $(BUILD_DIR)/obj/libc_trampolines_m32.o
STUBS_S       := $(BUILD_DIR)/stubs_m32.S
STUBS_O       := $(BUILD_DIR)/obj/stubs_m32.o
RELOC_C       := $(BUILD_DIR)/reloc_m32.c
RELOC_O       := $(BUILD_DIR)/obj/reloc_m32.o
CLOSURE_MD    := $(BUILD_DIR)/CLOSURE_REPORT.md

DEPS := $(GAME_OBJS:.o=.d) $(SEM_OBJS:.o=.d) $(COMPAT_OBJS:.o=.d) $(DATA_OBJS:.o=.d) $(HAL_OBJS:.o=.d)

.PHONY: all debug san smoke clean help

all: $(BIN)

debug:
	+$(MAKE) DEBUG=1 UPSTREAM_DIR="$(UPSTREAM_DIR)" GAME_DIR="$(GAME_DIR)" m32/build/tfe_dbg

san:
	+$(MAKE) SAN=1 UPSTREAM_DIR="$(UPSTREAM_DIR)" GAME_DIR="$(GAME_DIR)" m32/build/tfe_san

smoke: $(BIN)
	./$(BIN) --smoke

help:
	@echo "Usage:"
	@echo "  GAME_DIR=/path/to/game make -j\$$(nproc)       # release build -> m32/build/tfe"
	@echo "  GAME_DIR=/path/to/game make debug -j\$$(nproc) # debug build   -> m32/build/tfe_dbg"
	@echo "  GAME_DIR=/path/to/game make smoke             # run headless --smoke test"
	@echo "  make clean                                    # remove m32/build/"

.SECONDEXPANSION:

$(patsubst %,$(BUILD_DIR)/obj/game/%.o,$(GAME_C_RELS)): $(BUILD_DIR)/obj/game/%.o: $$(if $$(wildcard m32/overrides/$$*),m32/overrides/$$*,$(UP_SRC)/$$*) | $(MANIFEST_MK)
	@mkdir -p $(dir $@)
	$(CC) $(UP_CFLAGS) -c $< -o $@

$(patsubst %,$(BUILD_DIR)/obj/game/%.o,$(GAME_CPP_RELS)): $(BUILD_DIR)/obj/game/%.o: $$(if $$(wildcard m32/overrides/$$*),m32/overrides/$$*,$(UP_SRC)/$$*) | $(MANIFEST_MK)
	@mkdir -p $(dir $@)
	$(CXX) $(UP_CXXFLAGS) -x c++ -c $< -o $@

$(BUILD_DIR)/obj/sem/%.o: m32/semantic/%.c
	@mkdir -p $(dir $@)
	$(CC) $(UP_CFLAGS) -c $< -o $@

$(BUILD_DIR)/obj/compat/%.o: m32/compat/%.c
	@mkdir -p $(dir $@)
	$(CC) $(PORT_CFLAGS) -c $< -o $@

$(BUILD_DIR)/obj/data/%.o: $(GEN_DIR)/%.c $(MANIFEST_MK)
	@mkdir -p $(dir $@)
	$(CC) $(COMMON_M32) -O1 -c $< -o $@

$(BUILD_DIR)/obj/hal/hal_sdl2.o: src/hal/hal_sdl2.c
	@mkdir -p $(dir $@)
	$(CC) $(PORT_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

$(BUILD_DIR)/obj/hal/hal_ddraw.o: src/hal/hal_ddraw.c
	@mkdir -p $(dir $@)
	$(CC) $(PORT_CFLAGS) -c $< -o $@

$(BUILD_DIR)/obj/hal/hal_audio.o: src/hal/hal_audio.c
	@mkdir -p $(dir $@)
	$(CC) $(PORT_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

$(BUILD_DIR)/obj/hal/hal_video.o: src/hal/hal_video.c
	@mkdir -p $(dir $@)
	$(CC) $(PORT_CFLAGS) -c $< -o $@

$(GAME_LIB): $(GAME_OBJS) $(SEM_OBJS)
	@mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $^

$(SYM_LD): $(GAME_OBJS) $(SEM_OBJS) $(COMPAT_OBJS) $(DATA_OBJS) $(HAL_OBJS) m32/tools/gen_syms.py m32/tools/peimg_lite.py $(MANIFEST_MK)
	@mkdir -p $(dir $@)
	@printf '%s\n' $(GAME_OBJS) $(SEM_OBJS) $(COMPAT_OBJS) $(DATA_OBJS) $(HAL_OBJS) > $(OBJLIST)
	python3 m32/tools/gen_syms.py --upstream "$(UPSTREAM_DIR)" --game-dir "$(GAME_DIR)" --gen-dir "$(GEN_DIR)" \
		--objlist $(OBJLIST) --out-ld $(SYM_LD) --out-tramp $(TRAMP_S) \
		--out-stubs $(STUBS_S) --out-reloc $(RELOC_C) --out-report $(CLOSURE_MD)

$(TRAMP_S) $(STUBS_S) $(RELOC_C): $(SYM_LD)
	@test -f $@

$(TRAMP_O): $(TRAMP_S)
	@mkdir -p $(dir $@)
	$(CC) -m32 -fno-pic -fno-pie -c $< -o $@

$(STUBS_O): $(STUBS_S)
	@mkdir -p $(dir $@)
	$(CC) -m32 -fno-pic -fno-pie -c $< -o $@

$(RELOC_O): $(RELOC_C)
	@mkdir -p $(dir $@)
	$(CC) -m32 -fno-pic -fno-pie -O1 -c $< -o $@

$(BIN): $(HAL_OBJS) $(COMPAT_OBJS) $(DATA_OBJS) $(GAME_LIB) $(TRAMP_O) $(STUBS_O) $(RELOC_O) $(SYM_LD)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $(HAL_OBJS) $(COMPAT_OBJS) $(DATA_OBJS) \
		-Wl,--whole-archive $(GAME_LIB) -Wl,--no-whole-archive \
		$(TRAMP_O) $(STUBS_O) $(RELOC_O) $(SYM_LD) -o $@ $(SDL_LIBS) -lpthread -lm
	@file $@

clean:
	rm -rf m32/build

-include $(DEPS)
