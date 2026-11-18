#include "badges.h"
#include "trace.h"

typedef struct {
    gint64 next_check;
    gboolean pending;
    char *markup;
} CachedBadges;

typedef struct {
    char *path;
    char *markup;
} CountJob;

static GHashTable *cache;
static GThreadPool *workers;
static guint64 generation;

/* Release a cache value.
 * Parameters: data - owned cache value.
 * Returns: None. */
static void free_badges(gpointer data)
{
    g_printerr("data=%p\n", data);
    CachedBadges *value = data;
    g_free(value->markup);
    g_free(value);
    g_printerr("None\n");
}

/* Update a cached result on the GTK main thread.
 * Parameters: data - completed job.
 * Returns: G_SOURCE_REMOVE. */
static gboolean finish_count(gpointer data)
{
    g_printerr("data=%p\n", data);
    CountJob *job = data;
    CachedBadges *value = g_hash_table_lookup(cache, job->path);
    if (g_strcmp0(value->markup, job->markup) != 0)
        generation++;
    g_free(value->markup);
    value->markup = job->markup;
    value->next_check = g_get_monotonic_time() + 5 * G_TIME_SPAN_SECOND;
    value->pending = FALSE;
    g_free(job->path);
    g_free(job);
    g_printerr("%d\n", G_SOURCE_REMOVE);
    return G_SOURCE_REMOVE;
}

/* Run the read-only Git counter off GTK's main thread and format positive counts.
 * Parameters: data - count job; unused - thread pool context.
 * Returns: None. */
static void run_count(gpointer data, gpointer unused)
{
    g_printerr("data=%p unused=%p\n", data, unused);
    CountJob *job = data;
    const char *helper = g_getenv("GIT_FOLDER_COUNTS_HELPER");
    if (!helper || !*helper)
        helper = GIT_FOLDER_COUNTS_HELPER;
    char *argv[] = {(char *)helper, "--", job->path, NULL};
    g_autofree char *output = NULL;
    gint status = 0;
    g_autofree char *dot_git = g_build_filename(job->path, ".git", NULL);
    g_autofree char *bare_head = g_build_filename(job->path, "HEAD", NULL);
    if ((g_file_test(dot_git, G_FILE_TEST_EXISTS) || g_file_test(bare_head, G_FILE_TEST_IS_REGULAR)) &&
        g_spawn_sync(NULL, argv, NULL, G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL,
                     &output, NULL, &status, NULL) && g_spawn_check_wait_status(status, NULL)) {
        g_auto(GStrv) parts = g_strsplit(g_strstrip(output), " ", -1);
        if (g_strv_length(parts) == 2) {
            guint64 red = g_ascii_strtoull(parts[0], NULL, 10);
            guint64 purple = g_ascii_strtoull(parts[1], NULL, 10);
            g_autoptr(GString) tags = g_string_new(NULL);
            if (red)
                g_string_append_printf(tags, "<span foreground='#ff8188' background='#31242a' weight='bold'>%" G_GUINT64_FORMAT "</span>", red);
            if (red && purple)
                g_string_append(tags, "  ");
            if (purple)
                g_string_append_printf(tags, "<span foreground='#e1baff' background='#30233d' weight='bold'>%" G_GUINT64_FORMAT "</span>", purple);
            if (tags->len > 0)
                job->markup = g_string_free(g_steal_pointer(&tags), FALSE);
        }
    }
    g_idle_add(finish_count, job);
    g_printerr("None\n");
}

/* Return cached markup and schedule bounded background refreshes.
 * Parameters: file - folder GFile, potentially nonlocal or NULL.
 * Returns: owned markup, or NULL when there are no available badges. */
char *git_folder_badges(GFile *file)
{
    g_printerr("file=%p\n", (void *)file);
    g_autofree char *path = file ? g_file_get_path(file) : NULL;
    char *markup = NULL;
    if (path) {
        if (!cache) {
            cache = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, free_badges);
            workers = g_thread_pool_new(run_count, NULL, 4, FALSE, NULL);
        }
        gint64 now = g_get_monotonic_time();
        CachedBadges *value = g_hash_table_lookup(cache, path);
        if (!value && g_hash_table_size(cache) >= 2048) {
            GHashTableIter iter;
            gpointer item;
            g_hash_table_iter_init(&iter, cache);
            while (g_hash_table_iter_next(&iter, NULL, &item)) {
                CachedBadges *old = item;
                if (!old->pending && old->next_check < now)
                    g_hash_table_iter_remove(&iter);
            }
        }
        if (!value && g_hash_table_size(cache) < 2048) {
            value = g_new0(CachedBadges, 1);
            g_hash_table_insert(cache, g_strdup(path), value);
        }
        if (value && workers && !value->pending && value->next_check <= now &&
            g_thread_pool_unprocessed(workers) < 96) {
            CountJob *job = g_new0(CountJob, 1);
            job->path = g_strdup(path);
            value->pending = TRUE;
            g_thread_pool_push(workers, job, NULL);
        }
        if (value)
            markup = g_strdup(value->markup);
    }
    g_printerr("%s\n", markup ? markup : "None");
    return markup;
}

/* Expose the number of changed results for views that need to resize.
 * Parameters: none.
 * Returns: current badge generation. */
guint64 git_folder_badge_generation(void)
{
    g_printerr("parameters=none\n");
    g_printerr("%" G_GUINT64_FORMAT "\n", generation);
    return generation;
}
