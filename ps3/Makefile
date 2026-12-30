# Runs inside the PSL1GHT container (see the top-level Makefile)
include $(PSL1GHT)/ppu_rules
OUT := build/ps3
CF := -O3 -mcpu=cell -std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-result -ffast-math -fno-strict-aliasing $(MACHDEP) $(LIBPSL1GHT_INC)
ifneq ($(EMU),)
CF += -DEMU      # test build: checks every command list
endif
LIBS := $(LIBPSL1GHT_LIB) -lrsx -lgcm_sys -lio -laudio -lsysutil -lsysmodule -lrt -llv2 -lm
COMMON := common/gfx.c common/font_data.c common/snd.c common/r3d.c common/mtl.c platform/ps3.c platform/gpu_rsx.c
hills_ID := SLMHILL01
city_ID := SLMCITY01
hills_TITLE := Salam w Ahmad - Talaat w Galbat
city_TITLE := Salam w Ahmad - Wlid Al-Mahalla
GAMES ?= hills city
all: $(foreach g,$(GAMES),$(OUT)/$(g).pkg)
$(OUT)/shaders.o: $(wildcard ps3/shaders/*)
	@mkdir -p $(OUT)/sh
	sh ps3/shaders/build.sh $(OUT)/sh
	sh ps3/shaders/pack.sh $(OUT)/sh $(OUT)/shaders.s
	ppu-gcc -mcpu=cell -c -o $@ $(OUT)/shaders.s
define GAME
$(1)_OBJ := $(patsubst %.c,$(OUT)/o/%.o,$(wildcard $(1)/*.c) $(COMMON))
$(OUT)/$(1).elf: $$($(1)_OBJ) $(OUT)/shaders.o
	ppu-gcc $(MACHDEP) -Wl,--gc-sections -o $$@ $$^ $(LIBS)
$(OUT)/$(1).pkg: $(OUT)/$(1).elf ps3/$(1)_icon.png ps3/$(1)_assets.txt $(wildcard assets/* assets/ps3/*)
	@mkdir -p $(OUT)/$(1)_pkg/USRDIR/assets
	ppu-strip $$< -o $(OUT)/$(1)_s.elf
	sprxlinker $(OUT)/$(1)_s.elf
	make_self_npdrm $(OUT)/$(1)_s.elf $(OUT)/$(1)_pkg/USRDIR/EBOOT.BIN UP0001-$($(1)_ID)_00-0000000000000000
	cp ps3/$(1)_icon.png $(OUT)/$(1)_pkg/ICON0.PNG
	cd assets && cp $$$$(cat ../ps3/$(1)_assets.txt) ../$(OUT)/$(1)_pkg/USRDIR/assets/
	sh ps3/near.sh $(1) $(OUT)/$(1)_pkg/USRDIR/assets
	sfo.py --title "$($(1)_TITLE)" --appid "$($(1)_ID)" -f $(PS3DEV)/bin/sfo.xml $(OUT)/$(1)_pkg/PARAM.SFO
	pkg.py --contentid UP0001-$($(1)_ID)_00-0000000000000000 $(OUT)/$(1)_pkg/ $$@ > /dev/null
	cp $$@ $(OUT)/$(1).gnpdrm.pkg
	package_finalize $(OUT)/$(1).gnpdrm.pkg
endef
$(foreach g,$(GAMES),$(eval $(call GAME,$(g))))
$(OUT)/o/%.o: %.c $(wildcard common/*.h hills/*.h city/*.h)
	@mkdir -p $(dir $@)
	ppu-gcc $(CF) -c -o $@ $<
.SECONDARY:
