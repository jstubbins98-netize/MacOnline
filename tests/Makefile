# Host-side checks for MacOnline!
#
#   make -C tests          run the terminal emulator unit tests
#   make -C tests check    also type-check the Toolbox code against stubs
#
# These run on any modern machine. The real application is built with
# Retro68 (see ../README.md).

CC ?= cc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -O1
STUBFLAGS = -std=gnu89 -fsyntax-only -Wall -Wextra -Wno-pointer-sign \
            -Wno-multichar -Wno-unused-parameter -Imacstubs

MACSRC = ../src/main.c ../src/serial.c ../src/settings.c ../src/capture.c ../src/receive.c ../src/send.c

all: run

test_term: test_term.c ../src/term.c ../src/term.h
	$(CC) $(CFLAGS) -o $@ test_term.c ../src/term.c

test_internet: test_internet.c ../src/internet.c ../src/internet.h
	$(CC) $(CFLAGS) -o $@ test_internet.c ../src/internet.c

test_wifi: test_wifi.c ../src/wifi.h
	$(CC) $(CFLAGS) -o $@ test_wifi.c

test_receive: test_receive.c ../src/xmodem.c ../src/receive.c ../src/xmodem.h ../src/receive.h
	$(CC) $(CFLAGS) -std=gnu89 -Wno-unused-parameter -Wno-multichar -Imacstubs -o $@ test_receive.c ../src/xmodem.c ../src/receive.c

run: test_term test_internet test_wifi test_receive
	./test_term
	./test_internet
	./test_wifi
	./test_receive

# Host GCC does not understand "\p" Pascal string literals, so those
# warnings are filtered out; anything else fails the check.
stubs:
	@for f in $(MACSRC); do \
	  out=$$($(CC) $(STUBFLAGS) $$f 2>&1 | grep -v 'unknown escape sequence' | grep -E 'error|warning'); \
	  if [ -n "$$out" ]; then echo "$$out"; exit 1; fi; \
	done; echo "Toolbox code type-checks against stubs"

check: run stubs

clean:
	rm -f test_term test_internet test_wifi test_receive

.PHONY: all run stubs check clean
