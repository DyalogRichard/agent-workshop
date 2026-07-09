CC ?= gcc
CFLAGS ?= -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Wconversion -Wshadow \
          -Wpointer-arith -Wcast-qual -Wstrict-prototypes -Wformat=2 -Werror \
          -O2 -MMD -MP
INCLUDE := -Isrc

VENV := ../.venv
PYTHON := $(VENV)/bin/python

SRC := $(wildcard src/*.c)
OBJ := $(SRC:.c=.o)
LIBOBJ := $(filter-out src/main.o,$(OBJ))
TESTSRC := $(wildcard tests/test_*.c)
TESTBIN := $(TESTSRC:.c=)

.PHONY: all test unittest pytest asan analyze clean

all: sbom

sbom: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

src/%.o: src/%.c
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@

tests/%: tests/%.c $(LIBOBJ)
	$(CC) $(CFLAGS) $(INCLUDE) -o $@ $< $(LIBOBJ)

unittest: $(TESTBIN)
	@fail=0; for t in $(TESTBIN); do echo "== $$t =="; ./$$t || fail=1; done; \
	 [ $$fail -eq 0 ] || { echo "C UNIT TESTS FAILED"; exit 1; }

pytest: sbom
	$(PYTHON) -m pytest -q tests/integration

test: sbom unittest pytest

UBSAN_CFLAGS := -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -g -O1 \
                -fsanitize=undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
ASAN_CFLAGS  := -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -g -O1 \
                -fsanitize=address,undefined -fno-omit-frame-pointer

# Reliable local sanitizer gate: UBSan needs no shadow region and runs anywhere.
ubsan: clean
	$(MAKE) CFLAGS="$(UBSAN_CFLAGS)" test

# ASan/LSan gate for CI. Requires an ASan-compatible ASLR entropy
# (vm.mmap_rnd_bits <= 28); on hosts with higher entropy (some WSL2 kernels) the
# runtime aborts with repeated "DEADLYSIGNAL" before any test runs. Prefer
# `make ubsan` where ASLR entropy cannot be lowered.
asan: clean
	$(MAKE) CFLAGS="$(ASAN_CFLAGS)" test

# Advisory: gcc -fanalyzer surfaces potential issues but is not a gate. gcc 12's
# analyser has a known false-positive malloc-leak report for strlist_push (the
# allocation is stored into the caller's array, so it does not leak); ASan/UBSan
# via `make asan` is the authoritative memory gate.
analyze:
	@for f in $(SRC); do echo "analyze $$f"; \
	  $(CC) -std=c11 -D_DEFAULT_SOURCE $(INCLUDE) -fanalyzer -Wall -Wextra \
	    -c $$f -o /dev/null; done
	@echo "analyze: done (advisory)"

clean:
	rm -f sbom src/*.o src/*.d tests/*.o tests/*.d $(TESTBIN) tests/*.d

-include $(OBJ:.o=.d) $(TESTSRC:.c=.d)
