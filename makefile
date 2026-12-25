NAME = GTACE
DESCRIPTION = "GTA-CE"

CFLAGS = -Wall -Wextra -Oz

GFX_C = src/gfx/palette.c src/gfx/tileset.c src/gfx/person.c src/gfx/car.c src/gfx/crate.c
EXTRA_C_SOURCES = $(GFX_C)
EXTRA_HEADERS = src/gfx/gfx.h src/gfx/places.h
EXTRA_CLEAN = rm -f src/gfx/*.c src/gfx/*.h src/gfx/*.lst

include $(shell cedev-config --makefile)

.PHONY: check-size

# runs on every plain make
build: check-size
check-size: target
	$(Q)sh tools/check-size.sh $(BINDIR)/$(TARGETOBJ) 57344

src/gfx/gfx.h: src/gfx/convimg.yaml src/gfx/tileset.png src/gfx/person.png src/gfx/car.png src/gfx/crate.png
	$(Q)cd src/gfx && $(CONVIMG) -l 2
	$(Q)touch $@

# convimg writes these together with gfx.h
$(GFX_C): src/gfx/gfx.h ;

# The city, four files that go on the calculator next to the program, and a header
# with the places in it
MAPS = $(foreach n,0 1 2 3,$(BINDIR)/GTAMAP$n.8xv)
build: $(MAPS)
$(OBJDIR)/city.stamp: tools/make_city.py
	$(Q)$(call MKDIR,$(OBJDIR)/city)
	$(Q)python3 $< $(OBJDIR)/city src/gfx/places.h
	$(Q)touch $@
src/gfx/places.h: $(OBJDIR)/city.stamp ;
$(BINDIR)/%.8xv: $(OBJDIR)/city.stamp
	$(Q)$(call MKDIR,$(BINDIR))
	$(Q)$(CONVBIN) -l 2 -r -j bin -k 8xv -n $* -i $(OBJDIR)/city/$*.bin -o $@

HOSTCC = cc -std=c11 -Wall -Wextra -g -O1 -fsanitize=address,undefined -Itests/fake
HOST_SOURCES = $(wildcard tests/fake/*.c) $(filter-out $(addprefix src/,main.c input.c render.c hud.c menu.c),$(wildcard src/*.c))
TESTS = $(patsubst tests/%.c,%,$(wildcard tests/test_*.c))

# "make -j4 check" runs the tests at the same time
.PHONY: check $(TESTS)
check: $(TESTS)
$(TESTS): $(GFX_C) $(OBJDIR)/city.stamp
	$(Q)$(HOSTCC) tests/$@.c $(HOST_SOURCES) $(GFX_C) -o $(OBJDIR)/$@
	$(Q)$(OBJDIR)/$@

# Plays a short script on an emulator. Run tools/emu/setup.sh once first.
.PHONY: emu
emu: build
	$(Q)cd $(OBJDIR) && ../tools/emu/build/run ../tools/emu/build/clibs ../$(BINDIR)/GTACE.8xp \
		$(foreach n,0 1 2 3,../$(BINDIR)/GTAMAP$n.8xv) < ../tools/emu/smoke.txt

# Plays the same game on this computer and on the emulated calculator, and
# compares checksums. This finds compiler bugs and 24-bit overflows.
.PHONY: same
same: build
	$(Q)$(MAKE) -s -C tests/target
	$(Q)$(HOSTCC) -Itests/target/src tests/target/src/*.c $(HOST_SOURCES) $(GFX_C) -o $(OBJDIR)/same
	$(Q)$(OBJDIR)/same > $(OBJDIR)/same-host.txt
	$(Q)echo "run 900000" | tools/emu/build/run tools/emu/build/clibs tests/target/bin/GTATEST.8xp \
		$(MAPS) | grep -E "on screen|FAIL" > $(OBJDIR)/same-calculator.txt
	$(Q)cmp $(OBJDIR)/same-host.txt $(OBJDIR)/same-calculator.txt && echo "same ok"
