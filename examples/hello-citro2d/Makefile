ifeq ($(strip $(DEVKITARM)),)
$(error DEVKITARM is not set: run this inside the 3ds-dev container)
endif

TOPDIR := $(CURDIR)
include $(DEVKITARM)/3ds_rules

TARGET := hello-citro2d
BUILD  := build
OUT    := $(BUILD)/$(TARGET)

APP_TITLE       := hello-citro2d
APP_DESCRIPTION := citro2d smoke test
APP_AUTHOR      := 3ds-dev-container

ARCH     := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CXXFLAGS := -g -Wall -Wextra -O2 -std=gnu++23 -mword-relocations -ffunction-sections \
            -fno-rtti -fno-exceptions $(ARCH) -D__3DS__ -I$(CTRULIB)/include
LDFLAGS  := -specs=3dsx.specs -g $(ARCH) -L$(CTRULIB)/lib
LIBS     := -lcitro2d -lcitro3d -lctru -lm

OBJECTS := $(patsubst source/%.cpp,$(BUILD)/%.o,$(wildcard source/*.cpp))

.PHONY: all clean
.DEFAULT_GOAL := all

all: $(OUT).3dsx

$(OUT).3dsx: $(OUT).elf $(OUT).smdh
	3dsxtool $< $@ --smdh=$(OUT).smdh

$(OUT).smdh: Makefile | $(BUILD)
	smdhtool --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" $(CTRULIB)/default_icon.png $@

$(OUT).elf: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@

$(BUILD)/%.o: source/%.cpp Makefile | $(BUILD)
	$(CXX) -MMD -MP $(CXXFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)

-include $(OBJECTS:.o=.d)
