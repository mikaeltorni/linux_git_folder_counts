#pragma once

#ifdef GIT_FOLDER_COUNTS_QUIET
/* Leave traces available in test builds without flooding desktop journals. */
#define g_printerr(...) do { if (0) g_printerr(__VA_ARGS__); } while (0)
#endif
