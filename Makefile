# Makefile for The Vault, a turn-based roguelike in C.
#
#   make        build the interactive application (./dungeon)
#   make test   build and run the automated tests (./tests)
#   make clean  remove the built executables

CC := gcc
CFLAGS := -Wall -Wextra -Wpedantic -std=c11 -g -O0

APP_SRC := main.c game.c ui.c i18n.c battle.c skills.c enemy_ai.c combat.c character.c items.c map.c bestiary.c rng.c enemies.c status.c events.c
TEST_SRC := test_application.c i18n.c battle.c skills.c enemy_ai.c combat.c character.c items.c map.c bestiary.c rng.c enemies.c status.c events.c

.PHONY: all app run test clean

all: app

app: $(APP_SRC)
	$(CC) $(CFLAGS) $(APP_SRC) -o dungeon

run: app
	./dungeon

test: $(TEST_SRC)
	$(CC) $(CFLAGS) $(TEST_SRC) -o tests
	./tests

clean:
	rm -f dungeon tests
