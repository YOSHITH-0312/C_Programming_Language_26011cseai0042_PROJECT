CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Iinclude
LDFLAGS ?=

APP_SRCS  := src/main.c src/reservation.c src/storage.c src/ui.c
TEST_SRCS := tests/test_reservation.c src/reservation.c src/storage.c

ifeq ($(OS),Windows_NT)
  EXE_EXT := .exe
  RM_CMD  := del /Q /F
else
  EXE_EXT :=
  RM_CMD  := rm -f
endif

APP_BIN  := velotransit$(EXE_EXT)
TEST_BIN := test_reservation$(EXE_EXT)

.PHONY: all build test run demo clean

all: build test

build: $(APP_BIN)

$(APP_BIN): $(APP_SRCS) include/reservation.h include/storage.h include/ui.h
	$(CC) $(CFLAGS) $(APP_SRCS) -o $(APP_BIN) $(LDFLAGS)

$(TEST_BIN): $(TEST_SRCS) include/reservation.h include/storage.h
	$(CC) $(CFLAGS) $(TEST_SRCS) -o $(TEST_BIN) -lm $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

run: $(APP_BIN)
	./$(APP_BIN)

demo: $(APP_BIN)
	./$(APP_BIN) --demo

clean:
	-$(RM_CMD) $(APP_BIN) $(TEST_BIN) bookings.csv.tmp 2>nul || true
