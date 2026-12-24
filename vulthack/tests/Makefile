# Unit tests for the parts of the Vulthack interface that are plain logic.
#
#   make check          build the tests and run them
#   make clean
#
# These need a C compiler and nothing else: no SDL, no game, no data files.
# The files under test are the ones the game itself is built from; stubs/
# stands in for the SDL headers they include for the sake of a few types.
#
# To test more of the interface, see TODO.md at the top of the tree.

SRCDIR = ..
BUILD = build

CC ?= cc
CFLAGS ?= -g -O1
WARNINGS = -Wall -Wextra

# use the sanitizers where the compiler has their libraries; SANITIZE= turns
# them off
SANITIZE := $(shell echo 'int main(void){return 0;}' | \
	$(CC) -fsanitize=address,undefined -x c - -o /dev/null 2>/dev/null && \
	echo -fsanitize=address,undefined -fno-sanitize-recover=undefined)

ALL_CFLAGS = $(CFLAGS) $(WARNINGS) $(SANITIZE) -Istubs -I$(SRCDIR)

# one test program for each file under test
TESTS = optparse wintree util evlogic maplogic layout
PROGRAMS = $(addprefix $(BUILD)/test_,$(TESTS))

# the other files under test that one of them needs
EXTRA_optparse = $(SRCDIR)/vh_util.c
EXTRA_wintree = $(SRCDIR)/vh_util.c
EXTRA_maplogic = $(SRCDIR)/vh_util.c
EXTRA_evlogic = $(SRCDIR)/vh_wintree.c $(SRCDIR)/vh_util.c
EXTRA_layout = $(SRCDIR)/vh_wintree.c $(SRCDIR)/vh_util.c

.PHONY: check clean

check: $(PROGRAMS)
	@failed=; for t in $(PROGRAMS); do \
		echo "== $$t"; \
		$$t || failed="$$failed $$t"; \
	done; \
	if [ -n "$$failed" ]; then echo "FAILED:$$failed"; exit 1; fi; \
	echo "all unit tests passed$(if $(SANITIZE),, (without sanitizers))"

.SECONDEXPANSION:
$(BUILD)/test_%: test_%.c $(SRCDIR)/vh_%.c $$(EXTRA_$$*) vtest.h stubs/SDL3/SDL.h $(wildcard $(SRCDIR)/*.h)
	@mkdir -p $(BUILD)
	$(CC) $(ALL_CFLAGS) -o $@ test_$*.c $(SRCDIR)/vh_$*.c $(EXTRA_$*)

clean:
	rm -rf $(BUILD)
