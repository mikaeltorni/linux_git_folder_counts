#pragma once

#include <gio/gio.h>

char *git_folder_badges(GFile *file);
guint64 git_folder_badge_generation(void);
