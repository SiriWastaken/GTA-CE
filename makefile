NAME = GTACE
DESCRIPTION = "GTA-CE"

CFLAGS = -Wall -Wextra -Oz

GFX_C = src/gfx/palette.c src/gfx/tileset.c src/gfx/player.c
EXTRA_C_SOURCES = $(GFX_C)
EXTRA_HEADERS = src/gfx/gfx.h
EXTRA_CLEAN = rm -f src/gfx/*.c src/gfx/*.h src/gfx/*.lst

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

# The city, four files that go on the calculator next to the program
MAPS = $(foreach n,0 1 2 3,$(BINDIR)/GTAMAP$n.8xv)
build: $(MAPS)
$(OBJDIR)/city.stamp: tools/make_city.py
	$(Q)$(call MKDIR,$(OBJDIR)/city)
	$(Q)python3 $< $(OBJDIR)/city
	$(Q)touch $@
$(BINDIR)/%.8xv: $(OBJDIR)/city.stamp
	$(Q)$(call MKDIR,$(BINDIR))
	$(Q)$(CONVBIN) -l 2 -r -j bin -k 8xv -n $* -i $(OBJDIR)/city/$*.bin -o $@

HOSTCC = cc -std=c11 -Wall -Wextra -g -O1 -fsanitize=address,undefined -Itests/fake
HOST_SOURCES = src/world.c src/player.c src/map_data.c

# "make -j2 check" runs both at once
.PHONY: check test_walk test_render
check: test_walk test_render
test_walk: $(HOST_SOURCES)
	$(Q)$(call MKDIR,$(OBJDIR))
	$(Q)$(HOSTCC) tests/test_walk.c $(HOST_SOURCES) -o $(OBJDIR)/test_walk
	$(Q)$(OBJDIR)/test_walk
test_render: $(HOST_SOURCES) $(GFX_C)
	$(Q)$(call MKDIR,$(OBJDIR))
	$(Q)$(HOSTCC) tests/test_render.c $(HOST_SOURCES) $(GFX_C) -o $(OBJDIR)/test_render
	$(Q)$(OBJDIR)/test_render
