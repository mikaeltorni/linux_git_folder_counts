#include <gtk/gtk.h>

/* Find the expected badge in a live Nautilus grid or list cell.
 * Parameters: widget - current native widget; desired - expected cell type.
 * Returns: true when the tested view displays an inline badge. */
static gboolean has_badge(GtkWidget *widget, const char *desired)
{
    g_printerr("widget=%p desired=%s\n", (void *)widget, desired);
    gboolean found = FALSE;
    if (GTK_IS_LABEL(widget) && g_str_equal(gtk_widget_get_name(widget), "git-folder-count-badge") &&
        g_strcmp0(gtk_label_get_text(GTK_LABEL(widget)), "P  2  1") == 0 &&
        gtk_widget_get_mapped(widget) && GTK_IS_LABEL(gtk_widget_get_next_sibling(widget))) {
        for (GtkWidget *parent = widget; parent && !found; parent = gtk_widget_get_parent(parent))
            found = g_str_equal(G_OBJECT_TYPE_NAME(parent), desired);
    }
    for (GtkWidget *child = gtk_widget_get_first_child(widget); child && !found;
         child = gtk_widget_get_next_sibling(child))
        found = has_badge(child, desired);
    g_printerr("%d\n", found);
    return found;
}

/* Evaluate the real Nautilus process after its windows load.
 * Parameters: unused - timer data.
 * Returns: G_SOURCE_CONTINUE until success or timeout. */
static gboolean probe(gpointer unused)
{
    g_printerr("unused=%p\n", unused);
    static guint calls;
    if (++calls > 8)
        g_error("Nautilus did not show the expected inline Git badge");
    if (gtk_is_initialized()) {
        GListModel *windows = gtk_window_get_toplevels();
        const char *desired = g_getenv("GIT_FOLDER_COUNTS_TEST_VIEW");
        for (guint index = 0; index < g_list_model_get_n_items(windows); index++) {
            g_autoptr(GtkWidget) window = g_list_model_get_item(windows, index);
            if (has_badge(window, desired)) {
                g_application_quit(g_application_get_default());
                g_printerr("%d\n", G_SOURCE_REMOVE);
                return G_SOURCE_REMOVE;
            }
        }
    }
    g_printerr("%d\n", G_SOURCE_CONTINUE);
    return G_SOURCE_CONTINUE;
}

/* Schedule the probe inside the isolated Nautilus process.
 * Parameters: none.
 * Returns: None. */
__attribute__((constructor)) static void schedule_probe(void)
{
    g_printerr("parameters=none\n");
    g_timeout_add_seconds(1, probe, NULL);
    g_printerr("None\n");
}
