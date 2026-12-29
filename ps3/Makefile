# Runs inside the PSL1GHT container (see top-level Makefile)
include $(PSL1GHT)/ppu_rules
OUT := build/ps3
CF := -O3 -mcpu=cell -std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-result -ffast-math -fno-strict-aliasing $(MACHDEP) $(LIBPSL1GHT_INC)
LIBS := $(LIBPSL1GHT_LIB) -lrsx -lgcm_sys -lio -laudio -lsysutil -lsysmodule -lrt -llv2 -lm
COMMON := common/gfx.c common/font_data.c common/snd.c platform/ps3.c
hills_SRC := $(wildcard hills/*.c) $(COMMON)
city_SRC := $(wildcard city/*.c) $(COMMON)
hills_ID := SLMHILL01
city_ID := SLMCITY01
hills_TITLE := Salam w Ahmad - Talaat w Galbat
city_TITLE := Salam w Ahmad - Wlid Al-Mahalla
GAMES ?= $(patsubst %/main.c,%,$(wildcard hills/main.c city/main.c))
all: $(foreach g,$(GAMES),$(OUT)/$(g).pkg)
define GAME
$(OUT)/$(1).elf: $$($(1)_SRC) $$(wildcard common/*.h $(1)/*.h)
	@mkdir -p $(OUT)
	ppu-gcc $(CF) -Wl,--gc-sections -o $$@ $$($(1)_SRC) $(LIBS)
$(OUT)/$(1).pkg: $(OUT)/$(1).elf ps3/$(1)_icon.png
	@mkdir -p $(OUT)/$(1)_pkg/USRDIR
	ppu-strip $$< -o $(OUT)/$(1)_s.elf
	sprxlinker $(OUT)/$(1)_s.elf
	make_self_npdrm $(OUT)/$(1)_s.elf $(OUT)/$(1)_pkg/USRDIR/EBOOT.BIN UP0001-$($(1)_ID)_00-0000000000000000
	cp ps3/$(1)_icon.png $(OUT)/$(1)_pkg/ICON0.PNG
	sfo.py --title "$($(1)_TITLE)" --appid "$($(1)_ID)" -f $(PS3DEV)/bin/sfo.xml $(OUT)/$(1)_pkg/PARAM.SFO
	pkg.py --contentid UP0001-$($(1)_ID)_00-0000000000000000 $(OUT)/$(1)_pkg/ $$@
	cp $$@ $(OUT)/$(1).gnpdrm.pkg
	package_finalize $(OUT)/$(1).gnpdrm.pkg
endef
$(foreach g,$(GAMES),$(eval $(call GAME,$(g))))
