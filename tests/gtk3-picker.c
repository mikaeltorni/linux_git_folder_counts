#include <gtk/gtk.h>

static GtkTreeView *file_view;

/* Locate the file list in the native chooser.
 * Parameters: widget - child under inspection; unused - reserved traversal data.
 * Returns: None. */
static void find_file_list(GtkWidget *widget, gpointer unused)
{
    g_printerr("widget=%p unused=%p\n", (void *)widget, unused);
    if (GTK_IS_TREE_VIEW(widget) && g_object_get_data(G_OBJECT(widget), "fmq-name"))
        file_view = GTK_TREE_VIEW(widget);
    if (GTK_IS_CONTAINER(widget))
        gtk_container_forall(GTK_CONTAINER(widget), find_file_list, NULL);
    g_printerr("None\n");
}

/* Assert that the actual chooser paints both counts between icon and text.
 * Parameters: argc - argument count; argv - executable and fixture parent.
 * Returns: zero when the row has the expected badges. */
int main(int argc, char **argv)
{
    g_printerr("argc=%d argv=%p\n", argc, (void *)argv);
    g_assert_cmpint(argc, ==, 2);
    gtk_init(&argc, &argv);
    const char *late_module = g_getenv("GIT_FOLDER_COUNTS_TEST_LATE");
    GtkFileChooserAction action = late_module ? GTK_FILE_CHOOSER_ACTION_OPEN : GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER;
    GtkWidget *dialog = gtk_file_chooser_dialog_new("Pick a repository", NULL,
        action, "_Cancel", GTK_RESPONSE_CANCEL, NULL);
    g_assert_true(gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), argv[1]));
    gtk_widget_show_all(dialog);
    if (late_module)
        g_object_set(gtk_settings_get_default(), "gtk-modules", late_module, NULL);
    gint64 deadline = g_get_monotonic_time() + 4 * G_TIME_SPAN_SECOND;
    gboolean found = FALSE;
    while (g_get_monotonic_time() < deadline && !found) {
        while (g_main_context_iteration(NULL, FALSE)) {}
        gtk_container_forall(GTK_CONTAINER(dialog), find_file_list, NULL);
        if (file_view) {
            GtkTreeModel *model = gtk_tree_view_get_model(file_view);
            GtkTreeIter iter;
            if (model && gtk_tree_model_get_iter_first(model, &iter)) {
                GtkTreeViewColumn *column = gtk_tree_view_get_column(file_view, 0);
                GList *cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(column));
                if (g_list_length(cells) == 3) {
                    gtk_tree_view_column_cell_set_cell_data(column, model, &iter, FALSE, FALSE);
                    char *text = NULL;
                    g_object_get(g_list_nth_data(cells, 1), "text", &text, NULL);
                    found = g_strcmp0(text, "2  1") == 0;
                    g_free(text);
                }
                g_list_free(cells);
            }
        }
        g_usleep(25000);
    }
    g_assert_true(found);
    gtk_widget_destroy(dialog);
    g_printerr("0\n");
    return 0;
}
