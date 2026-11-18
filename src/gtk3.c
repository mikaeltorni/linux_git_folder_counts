#include <gtk/gtk.h>
#include <gmodule.h>

#include "badges.h"
#include "trace.h"

typedef struct {
    GtkWidget *tree;
    guint timer;
    guint64 generation;
} ViewRefresh;

/* Set a dedicated name-column renderer from the row's actual file.
 * Parameters: layout - name column; renderer - badge cell; model - chooser model;
 * iter - current row; unused - reserved data.
 * Returns: None. */
static void render_badges(GtkCellLayout *layout, GtkCellRenderer *renderer,
                          GtkTreeModel *model, GtkTreeIter *iter, gpointer unused)
{
    g_printerr("layout=%p renderer=%p model=%p iter=%p unused=%p\n",
              (void *)layout, (void *)renderer, (void *)model, (void *)iter, unused);
    g_autoptr(GFile) file = NULL;
    g_autofree char *markup = NULL;
    if (gtk_tree_model_get_n_columns(model) > 6 &&
        gtk_tree_model_get_column_type(model, 4) == G_TYPE_FILE &&
        gtk_tree_model_get_column_type(model, 6) == G_TYPE_BOOLEAN) {
        gboolean folder = FALSE;
        gtk_tree_model_get(model, iter, 4, &file, 6, &folder, -1);
        if (folder)
            markup = git_folder_badges(file);
    }
    g_object_set(renderer, "markup", markup ? markup : "", "visible", markup != NULL, NULL);
    g_printerr("None\n");
}

/* Refresh displayed folder statuses while the chooser is mapped.
 * Parameters: data - chooser refresh state.
 * Returns: G_SOURCE_CONTINUE. */
static gboolean refresh_view(gpointer data)
{
    g_printerr("data=%p\n", data);
    ViewRefresh *refresh = data;
    if (gtk_widget_get_mapped(refresh->tree)) {
        guint64 previous = refresh->generation;
        refresh->generation = git_folder_badge_generation();
        if (previous != refresh->generation)
            gtk_tree_view_column_queue_resize(gtk_tree_view_get_column(GTK_TREE_VIEW(refresh->tree), 0));
        gtk_widget_queue_draw(refresh->tree);
    }
    g_printerr("%d\n", G_SOURCE_CONTINUE);
    return G_SOURCE_CONTINUE;
}

/* Stop polling when the chooser is destroyed.
 * Parameters: data - owned view refresh state.
 * Returns: None. */
static void free_refresh(gpointer data)
{
    g_printerr("data=%p\n", data);
    ViewRefresh *refresh = data;
    g_source_remove(refresh->timer);
    g_free(refresh);
    g_printerr("None\n");
}

/* Attach the renderer to a GTK3 chooser list while leaving other trees alone.
 * Parameters: tree - candidate widget.
 * Returns: None. */
static void attach_view(GtkWidget *tree)
{
    g_printerr("tree=%p\n", (void *)tree);
    if (GTK_IS_TREE_VIEW(tree) &&
        g_strcmp0(g_object_get_data(G_OBJECT(tree), "fmq-name"), "file_list") == 0 &&
        !g_object_get_data(G_OBJECT(tree), "git-folder-counts")) {
        GtkTreeViewColumn *column = gtk_tree_view_get_column(GTK_TREE_VIEW(tree), 0);
        if (column) {
            GtkCellLayout *layout = GTK_CELL_LAYOUT(column);
            GtkCellArea *area = gtk_cell_layout_get_area(layout);
            GList *cells = gtk_cell_layout_get_cells(layout);
            if (GTK_IS_CELL_AREA_BOX(area) && g_list_length(cells) == 2 && GTK_IS_CELL_RENDERER_PIXBUF(cells->data) &&
                GTK_IS_CELL_RENDERER_TEXT(cells->next->data)) {
                GtkCellRenderer *badge = gtk_cell_renderer_text_new();
                g_object_set(badge, "xpad", 4, "visible", FALSE, NULL);
                /* The default cell layout packing shares the widest badge across all rows. */
                gtk_cell_area_box_pack_start(GTK_CELL_AREA_BOX(area), badge, FALSE, FALSE, FALSE);
                gtk_cell_layout_reorder(layout, badge, 1);
                gtk_cell_layout_set_cell_data_func(layout, badge, render_badges, NULL, NULL);
                ViewRefresh *refresh = g_new0(ViewRefresh, 1);
                refresh->tree = tree;
                refresh->timer = g_timeout_add_seconds(1, refresh_view, refresh);
                g_object_set_data_full(G_OBJECT(tree), "git-folder-counts", refresh, free_refresh);
            }
            g_list_free(cells);
        }
    }
    g_printerr("None\n");
}

/* Attach to new GTK3 chooser lists when they map.
 * Parameters: hint - emission metadata; length - number of argument values;
 * values - signal arguments; unused - reserved data.
 * Returns: TRUE to keep the hook installed. */
static gboolean map_hook(GSignalInvocationHint *hint, guint length,
                         const GValue *values, gpointer unused)
{
    g_printerr("hint=%p length=%u values=%p unused=%p\n", (void *)hint, length, (void *)values, unused);
    GtkWidget *widget = g_value_get_object(values);
    if (GTK_IS_TREE_VIEW(widget))
        attach_view(widget);
    g_printerr("%d\n", TRUE);
    return TRUE;
}

/* Attach to chooser views already open when GTK loads the module.
 * Parameters: widget - candidate widget; unused - traversal data.
 * Returns: None. */
static void attach_existing(GtkWidget *widget, gpointer unused)
{
    g_printerr("widget=%p unused=%p\n", (void *)widget, unused);
    if (GTK_IS_TREE_VIEW(widget))
        attach_view(widget);
    else if (GTK_IS_CONTAINER(widget))
        gtk_container_forall(GTK_CONTAINER(widget), attach_existing, NULL);
    g_printerr("None\n");
}

/* Inspect existing GTK3 windows once module loading completes.
 * Parameters: unused - idle task context.
 * Returns: G_SOURCE_REMOVE. */
static gboolean scan_existing_windows(gpointer unused)
{
    g_printerr("unused=%p\n", unused);
    GList *windows = gtk_window_list_toplevels();
    for (GList *item = windows; item; item = item->next) {
        if (gtk_widget_get_mapped(item->data))
            attach_existing(item->data, NULL);
    }
    g_list_free(windows);
    g_printerr("%d\n", G_SOURCE_REMOVE);
    return G_SOURCE_REMOVE;
}

/* Register the GTK3 module's widget hook when GTK loads the module.
 * Parameters: argc - application argument count; argv - application argument array.
 * Returns: None. */
G_MODULE_EXPORT void gtk_module_init(gint *argc, gchar ***argv)
{
    g_printerr("argc=%p argv=%p\n", (void *)argc, (void *)argv);
    gpointer klass = g_type_class_ref(GTK_TYPE_WIDGET);
    guint signal = g_signal_lookup("map", GTK_TYPE_WIDGET);
    if (signal)
        g_signal_add_emission_hook(signal, 0, map_hook, NULL, NULL);
    g_type_class_unref(klass);
    g_idle_add(scan_existing_windows, NULL);
    g_printerr("None\n");
}

/* Keep GTK's callback code resident if the display's module list changes.
 * Parameters: module - GTK's loader handle.
 * Returns: NULL on successful module initialization. */
G_MODULE_EXPORT const gchar *g_module_check_init(GModule *module)
{
    g_printerr("module=%p\n", (void *)module);
    g_module_make_resident(module);
    g_printerr("None\n");
    return NULL;
}
