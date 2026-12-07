# sim6801, the MC6801/HD6301/MC6800 simulator (MIT; see LICENSE).  It is
# built with mc6801-tools' instruction table, ../ld/m6801ops.c, and has
# the tools' version, ../VERSION.

VERSION := $(shell cat ../VERSION)

# CFLAGS and LDFLAGS may be replaced (rpmbuild sets its own); the language
# and warning flags are always used, and WERROR= turns off -Werror
CC      ?= gcc
CFLAGS  ?= -O2 -g
WERROR  ?= -Werror
ALL_CFLAGS = -std=c11 -Wall -Wextra $(WERROR) $(CPPFLAGS) -I../ld $(CFLAGS)
BUILD   := build

SIM_OBJS := $(BUILD)/src/sim6801.o $(BUILD)/ld/m6801ops.o

SIM := $(BUILD)/sim6801

# PREFIX is the directory the programs go to, as in the other tools'
# Makefiles; the man page is installed by doc/Makefile with the others
PREFIX ?= /usr/local/m6801-tools

.PHONY: all install test check sim-test man-test clean realclean clobber

all: $(SIM)

$(SIM): $(SIM_OBJS)
	$(CC) $(ALL_CFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD)/src/%.o: src/%.c | $(BUILD)/src
	$(CC) $(ALL_CFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/ld/%.o: ../ld/%.c | $(BUILD)/ld
	$(CC) $(ALL_CFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/src $(BUILD)/ld:
	mkdir -p $@

-include $(SIM_OBJS:.o=.d)

# the program prints VERSION (--version), so it is rebuilt when it changes
$(BUILD)/src/sim6801.o: ../VERSION
$(BUILD)/src/sim6801.o: ALL_CFLAGS += -DVERSION='"$(VERSION)"'

install: all
	install -d $(DESTDIR)$(PREFIX)
	install -m 755 $(SIM) $(DESTDIR)$(PREFIX)

# the sim suite assembles and links with the tools built in ../as and
# ../ld (AS01=, LD01=, OBJCOPY01= to use others), and needs python3; the
# man suite groff and python3
test check: sim-test man-test

sim-test man-test: all
	tests/run_tests.sh $(@:-test=)

clean realclean clobber:
	rm -rf $(BUILD)
