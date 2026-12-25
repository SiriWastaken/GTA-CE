# Builds main.c with the game's simulation for the calculator, see "make same".
NAME = GTATEST
DESCRIPTION = "GTA-CE self test"
CFLAGS = -Wall -Wextra -Oz -Isrc

GAME = ../../src
EXTRA_C_SOURCES = $(filter-out $(addprefix $(GAME)/,main.c input.c render.c hud.c menu.c save.c sprites.c),$(wildcard $(GAME)/*.c))

include $(shell cedev-config --makefile)
