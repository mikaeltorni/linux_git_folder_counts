#define _GNU_SOURCE
#include <dlfcn.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* Load the GTK4 integration in an application already linked to GTK4.
 * Parameters: none.
 * Returns: None. */
__attribute__((constructor)) static void load_gtk4(void)
{
#ifndef GIT_FOLDER_COUNTS_QUIET
    fprintf(stderr, "parameters=none\n");
#endif
    Dl_info own;
    if (dlsym(RTLD_DEFAULT, "gtk_widget_get_first_child") && dladdr(load_gtk4, &own)) {
        const char *end = strrchr(own.dli_fname, '/');
        char path[PATH_MAX];
        if (end && end - own.dli_fname < PATH_MAX) {
            int length = snprintf(path, sizeof(path), "%.*s/git-folder-counts-gtk4.so",
                                  (int)(end - own.dli_fname), own.dli_fname);
            if (length > 0 && (size_t)length < sizeof(path))
                dlopen(path, RTLD_NOW | RTLD_LOCAL);
        }
    }
#ifndef GIT_FOLDER_COUNTS_QUIET
    fprintf(stderr, "None\n");
#endif
}
