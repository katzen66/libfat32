CC ?= cc
CFLAGS ?= -Wall -Wextra -pedantic -I.

.PHONY: all clean sync-submodules

all: dir test-fat_getc

dir: dir.c libfat32.c libfat32.h mini-psx/FILE.h
	$(CC) $(CFLAGS) -o $@ dir.c libfat32.c

test-fat_getc: test-fat_getc.c libfat32.c libfat32.h mini-psx/FILE.h
	$(CC) $(CFLAGS) -o $@ test-fat_getc.c libfat32.c

# Sync submodule URLs from .gitmodules and update submodules to latest upstream commits
sync-submodules:
	git submodule sync --recursive
	git submodule update --init --recursive --remote

clean:
	rm -f dir test-fat_getc
