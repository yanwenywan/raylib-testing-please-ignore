# ---- OS detection ----
ifeq ($(OS),Windows_NT)
    PLATFORM_OS := WINDOWS
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Darwin)
        PLATFORM_OS := OSX
    else
        PLATFORM_OS := LINUX
    endif
endif

TARGET     := game
SRC_DIR    := src
ASSETS	   := assets
BUILD      := build
RAYLIB_SRC := vendor/raylib/src
RAYLIB_OUT := $(BUILD)/raylib
RAYLIB_LIB := $(RAYLIB_OUT)/libraylib.a
NFD_DIR    := vendor/nativefiledialog/src
 
# recursive wildcard: $(call rwildcard,dir/,pattern)
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))

SRCS := $(call rwildcard,$(SRC_DIR),*.c)
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(BUILD)/obj/%.o)
DEPS := $(OBJS:.o=.d)

# IMPORTANT: for zed to see the libs add them to compile_flags.txt
CFLAGS := -std=c2x -Wall -Wextra -g -I$(SRC_DIR) -I$(RAYLIB_SRC) -I$(NFD_DIR)/include -Ivendor/stb -MMD -MP
NFD_CFLAGS := -O2 -I$(NFD_DIR)/include

ifeq ($(PLATFORM_OS),WINDOWS)
    CC       := gcc
    CXX      := g++
    EXE      := .exe
    NFD_SRCS := nfd_common.c nfd_win.cpp
    LDLIBS   := -lopengl32 -lgdi32 -lwinmm -lole32 -luuid -lstdc++
else ifeq ($(PLATFORM_OS),OSX)
    CC     := clang
    NFD_SRCS := nfd_common.c nfd_cocoa.m
    NFD_CFLAGS += -Wno-deprecated-declarations
    LDLIBS   := -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework CoreAudio -framework AppKit -framework QuartzCore
else
    CC     := gcc
    NFD_SRCS   := nfd_common.c nfd_gtk.c
    NFD_CFLAGS += $(shell pkg-config --cflags gtk+-3.0)
    LDLIBS     := -lGL -lm -lpthread -ldl -lrt -lX11 $(shell pkg-config --libs gtk+-3.0)
endif

NFD_OBJS := $(NFD_SRCS:%=$(BUILD)/nfd/%.o)

BIN := $(BUILD)/$(TARGET)$(EXE)

.PHONY: all run clean distclean assets dist

all: $(BIN) assets

$(BIN): $(OBJS) $(NFD_OBJS) $(RAYLIB_LIB)
	$(CC) $(OBJS) $(NFD_OBJS) $(RAYLIB_LIB) $(LDLIBS) -o $@

$(BUILD)/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/nfd/%.c.o: $(NFD_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(NFD_CFLAGS) -c $< -o $@

$(BUILD)/nfd/%.m.o: $(NFD_DIR)/%.m
	@mkdir -p $(dir $@)
	$(CC) $(NFD_CFLAGS) -c $< -o $@

$(BUILD)/nfd/%.cpp.o: $(NFD_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(NFD_CFLAGS) -c $< -o $@
	
$(RAYLIB_LIB):
	@mkdir -p $(RAYLIB_OUT)
	$(MAKE) -C $(RAYLIB_SRC) PLATFORM=PLATFORM_DESKTOP RAYLIB_RELEASE_PATH=$(abspath $(RAYLIB_OUT))

assets:
	@mkdir -p $(BUILD)/assets
	cp -R $(ASSETS)/. $(BUILD)/assets/
	
run: all
	cd $(BUILD) && ./$(TARGET)$(EXE)

# clean only your code; distclean also rebuilds raylib next time
clean:
	rm -rf $(BUILD)/obj $(BIN)

distclean:
	rm -rf $(BUILD)
	$(MAKE) -C $(RAYLIB_SRC) clean

dist:
	cd $(BUILD) && zip -r ../$(TARGET)-$(PLATFORM_OS).zip $(TARGET)$(EXE) assets
	
-include $(DEPS)

# ------------------------------------------------------------------
# Targets
# ------------------------------------------------------------------
# make            Build the game and copy assets/ into build/
# make run        Build, then run the game
# make assets     Copy assets/ into build/assets/
# make dist       Build, then zip the game and assets into game-<OS>.zip
# make clean      Remove your object files and the executable (keeps compiled raylib)
# make distclean  Remove build/ and the zip, and clean raylib (next build recompiles raylib)
#
# RELEASE=1       Optimised build, e.g. `make dist RELEASE=1`. Run `make clean` when switching.
#
# Notes
# - On Windows, run make in the MinGW shell (MSYS2 / w64devkit)
# - Upgrade raylib: git -C vendor/raylib fetch --tags && git -C vendor/raylib checkout 6.2, then make distclean && make
# ------------------------------------------------------------------
