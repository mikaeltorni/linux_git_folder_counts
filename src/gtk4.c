#define _GNU_SOURCE
#include <dlfcn.h>
#include <gtk/gtk.h>

#include "badges.h"
#include "trace.h"

/* Insert or update the label alongside native row content.
 * Parameters: name - native name widget; file - folder represented by this row.
 * Returns: None. */
static void set_badges(GtkWidget *name, GFile *file)
{
    g_printerr("name=%p file=%p\n", (void *)name, (void *)file);
    g_autofree char *markup = git_folder_badges(file);
    GtkWidget *badge = gtk_widget_get_prev_sibling(name);
    if (!badge || g_strcmp0(gtk_widget_get_name(badge), "git-folder-count-badge") != 0) {
        badge = NULL;
        GtkWidget *parent = gtk_widget_get_parent(name);
        if (markup && GTK_IS_BOX(parent)) {
            GtkWidget *previous = gtk_widget_get_prev_sibling(name);
            badge = gtk_label_new(NULL);
            gtk_widget_set_name(badge, "git-folder-count-badge");
            gtk_widget_set_margin_end(badge, 4);
            gtk_box_insert_child_after(GTK_BOX(parent), badge, previous);
        }
    }
    if (badge) {
        if (g_strcmp0(gtk_label_get_label(GTK_LABEL(badge)), markup) != 0)
            gtk_label_set_markup(GTK_LABEL(badge), markup ? markup : "");
        gtk_widget_set_visible(badge, markup != NULL);
    }
    g_printerr("None\n");
}

/* Update a GTK4 chooser name cell from the metadata available for its row.
 * Parameters: row - GtkFileChooserCell.
 * Returns: None. */
static void update_chooser_cell(GtkWidget *row)
{
    g_printerr("row=%p\n", (void *)row);
    GtkWidget *box = gtk_widget_get_first_child(row);
    if (GTK_IS_BOX(box)) {
        GtkWidget *icon = gtk_widget_get_first_child(box);
        GtkWidget *name = gtk_widget_get_last_child(box);
        if (icon && GTK_IS_INSCRIPTION(name) &&
            g_strcmp0(G_OBJECT_TYPE_NAME(icon), "GtkFileThumbnail") == 0) {
            g_autoptr(GFileInfo) info = NULL;
            g_object_get(row, "item", &info, NULL);
            GFile *file = NULL;
            if (info && (g_file_info_get_file_type(info) == G_FILE_TYPE_DIRECTORY ||
                         g_file_info_get_attribute_boolean(info, G_FILE_ATTRIBUTE_STANDARD_IS_SYMLINK))) {
                GObject *object = g_file_info_get_attribute_object(info, "standard::file");
                if (G_IS_FILE(object))
                    file = G_FILE(object);
            }
            set_badges(name, file);
        }
    }
    g_printerr("None\n");
}

/* Find the native filename label by its enclosing view style class.
 * Parameters: widget - current widget; labels_class - expected container CSS class;
 * within_labels - whether the label container has been reached.
 * Returns: the native filename label, or NULL. */
static GtkWidget *find_filename(GtkWidget *widget, const char *labels_class, gboolean within_labels)
{
    g_printerr("widget=%p labels_class=%s within_labels=%d\n", (void *)widget, labels_class, within_labels);
    within_labels |= gtk_widget_has_css_class(widget, labels_class);
    GtkWidget *name = NULL;
    if (within_labels && GTK_IS_LABEL(widget) &&
        !g_str_equal(gtk_widget_get_name(widget), "git-folder-count-badge"))
        name = widget;
    for (GtkWidget *child = gtk_widget_get_first_child(widget); child && !name;
         child = gtk_widget_get_next_sibling(child))
        name = find_filename(child, labels_class, within_labels);
    g_printerr("%p\n", (void *)name);
    return name;
}

/* Resolve a Nautilus view item through the public Nautilus extension ABI.
 * Parameters: row - native list or grid cell; type - native widget class name.
 * Returns: None. */
static void update_nautilus_cell(GtkWidget *row, const char *type)
{
    g_printerr("row=%p type=%s\n", (void *)row, type);
    GFile *(*get_location)(gpointer) = dlsym(RTLD_DEFAULT, "nautilus_file_info_get_location");
    gboolean (*is_directory)(gpointer) = dlsym(RTLD_DEFAULT, "nautilus_file_info_is_directory");
    const char *labels_class = g_str_equal(type, "NautilusGridCell") ?
        "icon-ui-labels-box" : "column-name-labels-box";
    GtkWidget *name = find_filename(row, labels_class, FALSE);
    if (GTK_IS_LABEL(name) && get_location && is_directory) {
        g_autoptr(GObject) item = NULL;
        g_autoptr(GObject) file_info = NULL;
        g_autoptr(GFile) file = NULL;
        g_object_get(row, "item", &item, NULL);
        if (item)
            g_object_get(item, "file", &file_info, NULL);
        if (file_info && is_directory(file_info))
            file = get_location(file_info);
        set_badges(name, file);
    }
    g_printerr("None\n");
}

/* Walk mapped widgets and update the native folder rows.
 * Parameters: widget - current widget; chooser - chooser subtree state; nautilus - Files process.
 * Returns: None. */
static void scan(GtkWidget *widget, gboolean chooser, gboolean nautilus)
{
    g_printerr("widget=%p chooser=%d nautilus=%d\n", (void *)widget, chooser, nautilus);
    if (gtk_widget_get_mapped(widget)) {
        const char *type = G_OBJECT_TYPE_NAME(widget);
        chooser |= g_str_equal(type, "GtkFileChooserWidget");
        if (chooser && g_str_equal(type, "GtkFileChooserCell"))
            update_chooser_cell(widget);
        else if (nautilus && (g_str_equal(type, "NautilusNameCell") || g_str_equal(type, "NautilusGridCell")))
            update_nautilus_cell(widget, type);
        else {
            for (GtkWidget *child = gtk_widget_get_first_child(widget); child;
                 child = gtk_widget_get_next_sibling(child))
                scan(child, chooser, nautilus);
        }
    }
    g_printerr("None\n");
}

/* Refresh all windows after GTK has finished initialization.
 * Parameters: unused - timer context.
 * Returns: G_SOURCE_CONTINUE. */
static gboolean refresh_windows(gpointer unused)
{
    g_printerr("unused=%p\n", unused);
    if (gtk_is_initialized()) {
        GListModel *windows = gtk_window_get_toplevels();
        gboolean nautilus = dlsym(RTLD_DEFAULT, "nautilus_file_info_get_location") != NULL;
        for (guint index = 0; index < g_list_model_get_n_items(windows); index++) {
            g_autoptr(GtkWidget) window = g_list_model_get_item(windows, index);
            scan(window, FALSE, nautilus);
        }
    }
    g_printerr("%d\n", G_SOURCE_CONTINUE);
    return G_SOURCE_CONTINUE;
}

/* Schedule refresh from applications and portal processes that preload this GTK4 module.
 * Parameters: none.
 * Returns: None. */
__attribute__((constructor)) static void start(void)
{
    g_printerr("parameters=none\n");
    g_timeout_add(750, refresh_windows, NULL);
    g_printerr("None\n");
}
