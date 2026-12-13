# TikTok 3DS - devkitARM + libctru
# make          -> TikTok3DS.3dsx and TikTok3DS.cia
# make 3dsx     -> Homebrew Launcher build only
# make cia      -> installable build only
# make assets   -> regenerate icons, banner, mesh, font and sounds

ifeq ($(strip $(DEVKITARM)),)
$(error DEVKITARM is not set. Run: export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM)
endif

.DEFAULT_GOAL := all

TARGET    := TikTok3DS
BUILD     := build
CFLAGS    := -g -Wall -O2 -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS    += -Isource -I$(DEVKITPRO)/libctru/include -I$(DEVKITPRO)/portlibs/3ds/include
LDFLAGS   := -g -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -specs=3dsx.specs
LDFLAGS   += -L$(DEVKITPRO)/libctru/lib -L$(DEVKITPRO)/portlibs/3ds/lib
LIBS      := -lctru -lm -lturbojpeg

SOURCES   := source/main.c source/app.c source/draw.c source/logo3d.c source/sound.c source/search.c source/feed.c source/app_view.c source/app_menu.c source/app_panel.c source/live.c
OBJECTS   := $(patsubst source/%.c,$(BUILD)/%.o,$(SOURCES))

ICON      := gfx/icon48.png
BANNER    := $(BUILD)/banner.bnr

RSF       := cia.rsf

.PHONY: all 3dsx cia clean assets
all: $(TARGET).3dsx $(TARGET).cia
3dsx: $(TARGET).3dsx
cia: $(TARGET).cia

# the art is generated: do it once on a fresh checkout
ifeq ($(wildcard source/logo_mesh.h),)
$(info assets missing, running tools/gen_assets.py)
$(shell python3 tools/gen_assets.py)
endif

include $(DEVKITARM)/3ds_rules

$(BUILD):
	@mkdir -p $@

$(BUILD)/%.o: source/%.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(TARGET).elf: $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LIBS)

$(TARGET).smdh: $(ICON)
	smdhtool --create "TikTok 3DS" "TikTok feed for the Nintendo 3DS" "wsgmilo-bit" $(ICON) $@

$(BANNER): gfx/banner256.png gfx/banner.wav
	@mkdir -p $(BUILD)
	bannertool makebanner -i gfx/banner256.png -a gfx/banner.wav -o $@

$(RSF):
	sh tools/make_rsf.sh

$(TARGET).3dsx: $(TARGET).elf $(TARGET).smdh
	3dsxtool $< $@ --smdh=$(TARGET).smdh

$(TARGET).cia: $(TARGET).elf $(TARGET).smdh $(BANNER) $(RSF)
	makerom -f cia -o $@ -target t -exefslogo -elf $(TARGET).elf -icon $(TARGET).smdh \
		-banner $(BANNER) -rsf $(RSF) -major 1 -minor 8 -micro 0

assets:
	python3 tools/gen_assets.py

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).3dsx $(TARGET).cia $(TARGET).smdh

-include $(OBJECTS:.o=.d)
