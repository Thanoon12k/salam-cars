# make            -> Linux builds in build/
# make windows    -> build/win/*.exe   (SDLW = path to SDL2-x.y.z/x86_64-w64-mingw32)
# make ps3        -> build/ps3/*.pkg   (uses the hldtux/ps3dev-sdl2 docker image)
CC ?= gcc
CFLAGS = -O2 -g -Wall -Wno-misleading-indentation -Wno-unused-result
COMMON = common/gfx.c common/font_data.c common/snd.c common/r3d.c common/mtl.c
HILLS = $(wildcard hills/*.c) $(COMMON)
CITY = $(wildcard city/*.c) $(COMMON)
HDR = $(wildcard common/*.h hills/*.h city/*.h)
SDLW ?= third_party/SDL2/x86_64-w64-mingw32
DOCKER_IMG = hldtux/ps3dev-sdl2
all: build/hills build/city
build/hills: $(HILLS) platform/pc.c platform/gpu_gl.c $(HDR)
	@mkdir -p build; $(CC) $(CFLAGS) -o $@ $(HILLS) platform/pc.c platform/gpu_gl.c `sdl2-config --cflags --libs` -lGL -lm
build/city: $(CITY) platform/pc.c platform/gpu_gl.c $(HDR)
	@mkdir -p build; $(CC) $(CFLAGS) -o $@ $(CITY) platform/pc.c platform/gpu_gl.c `sdl2-config --cflags --libs` -lGL -lm
windows: build/win/hills.exe build/win/city.exe
build/win/%.exe: $(HILLS) $(CITY) platform/pc.c platform/gpu_gl.c $(HDR)
	@mkdir -p build/win
	x86_64-w64-mingw32-windres ps3/$*.rc -O coff -o build/win/$*.res
	x86_64-w64-mingw32-gcc -O2 -Wall -Wno-misleading-indentation -o $@ $(if $(filter hills,$*),$(HILLS),$(CITY)) platform/pc.c platform/gpu_gl.c build/win/$*.res -I$(SDLW)/include/SDL2 -L$(SDLW)/lib -static -lmingw32 -lSDL2main -lSDL2 -lopengl32 -lm -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid -mwindows
ps3:
	docker run --rm -v "$(CURDIR)":/src -w /src $(DOCKER_IMG) make -f ps3/Makefile
clean:
	rm -rf build
.PHONY: all windows ps3 clean
