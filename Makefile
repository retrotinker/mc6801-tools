.PHONY: all clean install install-man check clean-casdec

PREFIX=/usr/local/m6801-tools
MANDIR=/usr/local/share/man

# demo is not listed: it needs the tools installed and in PATH
DIRS=ar as ld sim6801

# a decoder for MC-10 cassette files, for the tests (not installed); the
# programs run on the simulator built in sim6801/, or on $(SIM6801)
CASDEC=tests/sim/casdec
SIM6801 ?= $(CURDIR)/sim6801/build/sim6801
export SIM6801

all clean install: $(DIRS)
	for i in $(DIRS) ;\
	do \
		$(MAKE) -C $$i DESTDIR=$(DESTDIR) PREFIX=$(PREFIX) $@ || exit 1;\
	done

clean: clean-casdec

# doc is not in DIRS, since building the manual needs pandoc and LaTeX
install: install-man

install-man:
	$(MAKE) -C doc DESTDIR=$(DESTDIR) MANDIR=$(MANDIR) install-man

# regression tests: compare outputs with the references in tests/ref;
# then the simulator's own tests
check: all $(CASDEC)
	tests/run.sh
	$(MAKE) -C sim6801 test

$(CASDEC): tests/sim/casdec.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ tests/sim/casdec.c

clean-casdec:
	rm -f $(CASDEC)
