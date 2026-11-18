CC ?= cc
GTK3_CFLAGS ?= $(shell pkg-config --cflags gtk+-3.0)
GTK3_LIBS ?= $(shell pkg-config --libs gtk+-3.0)
HELPER ?= $(HOME)/.local/lib/git-folder-counts/git-folder-counts
WARNINGS = -Wall -Wextra -Werror

.PHONY: all check
all: build/git-folder-counts-gtk3.so

build:
	mkdir -p $@

build/git-folder-counts-gtk3.so: src/gtk3.c src/badges.c src/badges.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(GTK3_CFLAGS) -fPIC -shared \
		-DGIT_FOLDER_COUNTS_HELPER='"$(HELPER)"' $(filter %.c,$^) -o $@ $(LDFLAGS) $(GTK3_LIBS)

build/test-gtk3-picker: tests/gtk3-picker.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(GTK3_CFLAGS) $< -o $@ $(LDFLAGS) $(GTK3_LIBS)

check: all build/test-gtk3-picker
	bash tests/test_counts.sh
	bash tests/test_picker.sh
