VERSION := 1.0.0

# CFLAGS and LDFLAGS may be replaced (rpmbuild sets its own); the language
# and warning flags are always used, and WERROR= turns off -Werror
CC      ?= gcc
CFLAGS  ?= -O2 -g
WERROR  ?= -Werror
ALL_CFLAGS = -std=c11 -Wall -Wextra $(WERROR) $(CPPFLAGS) $(CFLAGS) -DSIM6801_VERSION='"$(VERSION)"'
BUILD   := build

SIM_SRCS := $(wildcard src/*.c)
SIM_OBJS := $(SIM_SRCS:src/%.c=$(BUILD)/src/%.o)

SIM := $(BUILD)/sim6801

PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin

.PHONY: all install test check sim-test clean

all: $(SIM)

$(SIM): $(SIM_OBJS)
	$(CC) $(ALL_CFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD)/src/%.o: src/%.c | $(BUILD)/src
	$(CC) $(ALL_CFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/src:
	mkdir -p $@

-include $(SIM_OBJS:.o=.d)

# the program prints VERSION (--version), so it is rebuilt when it changes
$(BUILD)/src/sim6801.o: Makefile

# install sim6801 in BINDIR (default $(PREFIX)/bin, PREFIX default
# /usr/local); DESTDIR prefixes it for staged installs
install: all
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(SIM) $(DESTDIR)$(BINDIR)

test check: sim-test

sim-test: all
	tests/run_tests.sh $(@:-test=)

clean:
	rm -rf $(BUILD)
