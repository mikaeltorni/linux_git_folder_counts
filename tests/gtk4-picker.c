#include <gtk/gtk.h>

/* Search native widget descendants for the two counts before the name.
 * Parameters: widget - current widget; expected - expected visible counts.
 * Returns: whether the label has the expected text and placement. */
static gboolean has_badges(GtkWidget *widget, const char *expected)
{
    g_printerr("widget=%p expected=%s\n", (void *)widget, expected);
    gboolean found = g_strcmp0(gtk_widget_get_name(widget), "git-folder-count-badge") == 0 &&
        GTK_IS_LABEL(widget) && gtk_widget_get_visible(widget) &&
        g_strcmp0(gtk_label_get_text(GTK_LABEL(widget)), expected) == 0 &&
        g_str_has_prefix(gtk_label_get_label(GTK_LABEL(widget)), "<span foreground='#5eead4'") &&
        GTK_IS_INSCRIPTION(gtk_widget_get_next_sibling(widget));
    for (GtkWidget *child = gtk_widget_get_first_child(widget); child && !found;
         child = gtk_widget_get_next_sibling(child))
        found = has_badges(child, expected);
    g_printerr("%d\n", found);
    return found;
}

/* Model a chooser row whose file details do not include a symlink flag.
 * Parameters: widget - current widget; file - file whose metadata is incomplete.
 * Returns: whether the file's native row was found and updated. */
static gboolean omit_symlink_metadata(GtkWidget *widget, GFile *file)
{
    g_printerr("widget=%p file=%p\n", (void *)widget, (void *)file);
    gboolean found = FALSE;
    if (g_strcmp0(G_OBJECT_TYPE_NAME(widget), "GtkFileChooserCell") == 0) {
        g_autoptr(GFileInfo) info = NULL;
        g_object_get(widget, "item", &info, NULL);
        GObject *item = info ? g_file_info_get_attribute_object(info, "standard::file") : NULL;
        if (G_IS_FILE(item) && g_file_equal(G_FILE(item), file)) {
            g_file_info_remove_attribute(info, G_FILE_ATTRIBUTE_STANDARD_IS_SYMLINK);
            found = TRUE;
        }
    }
    for (GtkWidget *child = gtk_widget_get_first_child(widget); child && !found;
         child = gtk_widget_get_next_sibling(child))
        found = omit_symlink_metadata(child, file);
    g_printerr("%d\n", found);
    return found;
}

/* Verify the GTK4 chooser using real file items.
 * Parameters: argc - argument count; argv - executable and fixture parent.
 * Returns: zero when the native row shows both inline counts. */
int main(int argc, char **argv)
{
    g_printerr("argc=%d argv=%p\n", argc, (void *)argv);
    g_assert_cmpint(argc, ==, 2);
    gtk_init();
    GtkWidget *dialog = gtk_file_chooser_dialog_new("Pick a repository", NULL,
        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER, "_Cancel", GTK_RESPONSE_CANCEL, NULL);
    g_autoptr(GFile) folder = g_file_new_for_path(argv[1]);
    g_assert_true(gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), folder, NULL));
    gtk_window_present(GTK_WINDOW(dialog));
    const char *expected[] = {"P  2  1", "P  1"};
    for (guint test = 0; test < G_N_ELEMENTS(expected); test++) {
        if (test == 1) {
            g_autofree char *repo = g_build_filename(argv[1], "repository", NULL);
            char *git[] = {"git", "-C", repo, "update-ref", "refs/remotes/origin/topic", "HEAD", NULL};
            int status = -1;
            g_assert_true(g_spawn_sync(NULL, git, NULL, G_SPAWN_SEARCH_PATH,
                                       NULL, NULL, NULL, NULL, &status, NULL));
            g_assert_true(g_spawn_check_wait_status(status, NULL));
        }
        gint64 deadline = g_get_monotonic_time() + 10 * G_TIME_SPAN_SECOND;
        gboolean found = FALSE;
        while (g_get_monotonic_time() < deadline && !found) {
            while (g_main_context_iteration(NULL, FALSE)) {}
            found = has_badges(dialog, expected[test]);
            g_usleep(40000);
        }
        g_assert_true(found);
    }
    g_autoptr(GFile) repository = g_file_get_child(folder, "repository");
    g_autoptr(GFile) ordinary = g_file_get_child(folder, "ordinary-file");
    g_assert_true(gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), repository, NULL));
    g_assert_true(gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), folder, NULL));
    gboolean omitted = FALSE;
    gint64 deadline = g_get_monotonic_time() + 5 * G_TIME_SPAN_SECOND;
    while (g_get_monotonic_time() < deadline && !omitted) {
        while (g_main_context_iteration(NULL, FALSE)) {}
        omitted = omit_symlink_metadata(dialog, ordinary);
        g_usleep(40000);
    }
    g_assert_true(omitted);
    deadline = g_get_monotonic_time() + G_TIME_SPAN_SECOND;
    while (g_get_monotonic_time() < deadline) {
        while (g_main_context_iteration(NULL, FALSE)) {}
        g_usleep(40000);
    }
    g_assert_true(has_badges(dialog, expected[1]));
    gtk_window_destroy(GTK_WINDOW(dialog));
    g_printerr("0\n");
    return 0;
}
