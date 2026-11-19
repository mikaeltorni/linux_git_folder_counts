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

/* Verify the real chooser sizes the gap before each filename to the visible badges.
 * Parameters: argc - argument count; argv - executable and fixture parent.
 * Returns: zero when row text and space match the count and public badge visibility. */
int main(int argc, char **argv)
{
    g_printerr("argc=%d argv=%p\n", argc, (void *)argv);
    g_assert_true(argc == 2);
    gtk_init(&argc, &argv);
    const char *late_module = g_getenv("GIT_FOLDER_COUNTS_TEST_LATE");
    GtkFileChooserAction action = late_module ? GTK_FILE_CHOOSER_ACTION_OPEN : GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER;
    GtkWidget *dialog = gtk_file_chooser_dialog_new("Pick a repository", NULL,
        action, "_Cancel", GTK_RESPONSE_CANCEL, NULL);
    g_assert_true(gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), argv[1]));
    gtk_widget_show_all(dialog);
    if (late_module)
        g_object_set(gtk_settings_get_default(), "gtk-modules", late_module, NULL);
    const char *names[] = {"plain", "red", "purple", "repository", "public-zero"};
    const char *expected[] = {"", "P  1", "1", "P  2  1", "P"};
    int name_x[G_N_ELEMENTS(names)] = {0};
    int icon_end[G_N_ELEMENTS(names)] = {0};
    int badge_width[G_N_ELEMENTS(names)] = {0};
    int natural_width[G_N_ELEMENTS(names)] = {0};
    guint matched = 0;
    gboolean layout_ready = FALSE;
    gint64 deadline = g_get_monotonic_time() + 6 * G_TIME_SPAN_SECOND;
    while (g_get_monotonic_time() < deadline && matched < G_N_ELEMENTS(names)) {
        while (g_main_context_iteration(NULL, FALSE)) {}
        matched = 0;
        gtk_container_forall(GTK_CONTAINER(dialog), find_file_list, NULL);
        if (file_view) {
            GtkTreeModel *model = gtk_tree_view_get_model(file_view);
            GtkTreeViewColumn *column = gtk_tree_view_get_column(file_view, 0);
            GList *cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(column));
            GtkTreeIter iter;
            if (g_list_length(cells) == 3 && model && gtk_tree_model_get_iter_first(model, &iter)) {
                GtkCellRenderer *icon = g_list_nth_data(cells, 0);
                GtkCellRenderer *badge = g_list_nth_data(cells, 1);
                GtkCellRenderer *name = g_list_nth_data(cells, 2);
                do {
                    gtk_tree_view_column_cell_set_cell_data(column, model, &iter, FALSE, FALSE);
                    g_autofree char *label = NULL;
                    g_autofree char *text = NULL;
                    g_object_get(name, "text", &label, NULL);
                    g_object_get(badge, "text", &text, NULL);
                    for (guint i = 0; i < G_N_ELEMENTS(names); i++) {
                        if (g_strcmp0(names[i], label) != 0 || g_strcmp0(expected[i], text) != 0)
                            continue;
                        int icon_x = 0;
                        int icon_width = 0;
                        if (!gtk_tree_view_column_cell_get_position(column, icon, &icon_x, &icon_width) ||
                            !gtk_tree_view_column_cell_get_position(column, name, &name_x[i], NULL))
                            continue;
                        icon_end[i] = icon_x + icon_width;
                        if (*expected[i]) {
                            if (!gtk_tree_view_column_cell_get_position(column, badge, NULL, &badge_width[i]))
                                continue;
                            gtk_cell_renderer_get_preferred_width(badge, GTK_WIDGET(file_view), NULL, &natural_width[i]);
                        } else {
                            g_assert_false(gtk_cell_renderer_get_visible(badge));
                        }
                        matched++;
                    }
                } while (gtk_tree_model_iter_next(model, &iter));
            }
            g_list_free(cells);
            if (matched == G_N_ELEMENTS(names) && !layout_ready) {
                gtk_tree_view_column_queue_resize(column);
                layout_ready = TRUE;
                matched = 0;
            }
        }
        g_usleep(25000);
    }
    g_assert_true(matched == G_N_ELEMENTS(names));
    for (guint i = 0; i < G_N_ELEMENTS(names); i++) {
        g_printerr("%s: name=%d icon_end=%d badge=%d natural=%d\n",
                   names[i], name_x[i], icon_end[i], badge_width[i], natural_width[i]);
        g_assert_true(badge_width[i] == natural_width[i]);
        int gap = name_x[i] - icon_end[i] - badge_width[i];
        g_assert_true(gap >= 0 && gap <= 4);
    }
    gtk_widget_destroy(dialog);
    g_printerr("0\n");
    return 0;
}
