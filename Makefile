CC ?= cc
GTK3_CFLAGS ?= $(shell pkg-config --cflags gtk+-3.0)
GTK3_LIBS ?= $(shell pkg-config --libs gtk+-3.0)
GTK3_ABI = -DGLIB_VERSION_MIN_REQUIRED=GLIB_VERSION_2_72 -DGLIB_VERSION_MAX_ALLOWED=GLIB_VERSION_2_72
GTK4_CFLAGS ?= $(shell pkg-config --cflags gtk4)
GTK4_LIBS ?= $(shell pkg-config --libs gtk4)
HELPER ?= $(HOME)/.local/lib/git-folder-counts/git-folder-counts
BUILD_DIR ?= build
WARNINGS = -Wall -Wextra -Werror

.PHONY: all check
all: $(BUILD_DIR)/git-folder-counts-gtk3.so $(BUILD_DIR)/git-folder-counts-gtk4.so $(BUILD_DIR)/git-folder-counts-preload.so

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/git-folder-counts-gtk3.so: src/gtk3.c src/badges.c src/badges.h src/trace.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(GTK3_ABI) $(GTK3_CFLAGS) -fPIC -shared \
		-DGIT_FOLDER_COUNTS_HELPER='"$(HELPER)"' $(filter %.c,$^) -o $@ $(LDFLAGS) $(GTK3_LIBS) -lgmodule-2.0

$(BUILD_DIR)/git-folder-counts-gtk4.so: src/gtk4.c src/badges.c src/badges.h src/trace.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(GTK4_CFLAGS) -fPIC -shared \
		-DGIT_FOLDER_COUNTS_HELPER='"$(HELPER)"' $(filter %.c,$^) -o $@ $(LDFLAGS) $(GTK4_LIBS) -ldl

$(BUILD_DIR)/git-folder-counts-preload.so: src/preload.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -fPIC -shared $< -o $@ $(LDFLAGS) -ldl

$(BUILD_DIR)/test-gtk4-picker: tests/gtk4-picker.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -Wno-deprecated-declarations $(GTK4_CFLAGS) $< -o $@ $(LDFLAGS) $(GTK4_LIBS)

$(BUILD_DIR)/test-nautilus.so: tests/nautilus-probe.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(GTK4_CFLAGS) -fPIC -shared $< -o $@ $(LDFLAGS) $(GTK4_LIBS)

$(BUILD_DIR)/test-gtk3-picker: tests/gtk3-picker.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(GTK3_ABI) $(GTK3_CFLAGS) $< -o $@ $(LDFLAGS) $(GTK3_LIBS) -lgmodule-2.0

check: all $(BUILD_DIR)/test-gtk3-picker $(BUILD_DIR)/test-gtk4-picker $(BUILD_DIR)/test-nautilus.so
	bash tests/test_counts.sh
	python3 tests/test_public.py
	bash tests/test_picker.sh "$(BUILD_DIR)"
	bash tests/test_install.sh
	bash tests/test_xsettings.sh
