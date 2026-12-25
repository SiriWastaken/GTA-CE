NAME = GTACE
DESCRIPTION = "GTA-CE"

CFLAGS = -Wall -Wextra -Oz

include $(shell cedev-config --makefile)

.PHONY: check-size

# runs on every plain make
build: check-size
check-size: target
	$(Q)sh tools/check-size.sh $(BINDIR)/$(TARGETOBJ) 49152
