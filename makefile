NAME = GTACE
DESCRIPTION = "GTA-CE"

CFLAGS = -Wall -Wextra -Oz

GFX_C = src/gfx/palette.c src/gfx/tileset.c src/gfx/player.c
EXTRA_C_SOURCES = $(GFX_C) src/map_data.c
EXTRA_HEADERS = src/gfx/gfx.h
EXTRA_CLEAN = rm -f src/gfx/*.c src/gfx/*.h src/gfx/*.lst src/map_data.c

include $(shell cedev-config --makefile)

.PHONY: check-size

# runs on every plain make
build: check-size
check-size: target
	$(Q)sh tools/check-size.sh $(BINDIR)/$(TARGETOBJ) 49152

src/gfx/gfx.h: src/gfx/convimg.yaml src/gfx/tileset.png src/gfx/player.png
	$(Q)cd src/gfx && $(CONVIMG) -l 2
	$(Q)touch $@

# convimg writes these together with gfx.h
$(GFX_C): src/gfx/gfx.h ;

src/map_data.c: assets/maps/test.csv
	$(Q)$(CONVBIN) -l 2 -j csv -k c -i $< -o $@ -n map_tiles

.PHONY: check
check: src/map_data.c
	$(Q)$(call MKDIR,$(OBJDIR))
	$(Q)cc -std=c11 -Wall -Wextra -g -fsanitize=address,undefined \
		tests/test_walk.c src/world.c src/player.c src/map_data.c -o $(OBJDIR)/test_walk
	$(Q)$(OBJDIR)/test_walk
