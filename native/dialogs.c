/*
 * MIT License
 *
 * Copyright (c) Speeziq
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "app.h"

static void append_shortcut(GtkBox *box, const char *shortcut,
                            const char *description) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    GtkWidget *key = gtk_label_new(shortcut);
    GtkWidget *text = gtk_label_new(description);

    gtk_widget_add_css_class(key, "help-shortcut");
    gtk_widget_set_halign(key, GTK_ALIGN_START);
    gtk_widget_set_size_request(key, 150, -1);
    gtk_widget_set_halign(text, GTK_ALIGN_START);
    gtk_widget_set_hexpand(text, TRUE);
    gtk_box_append(GTK_BOX(row), key);
    gtk_box_append(GTK_BOX(row), text);
    gtk_box_append(box, row);
}

static void on_help_close(GtkButton *button, gpointer user_data) {
    (void)button;
    gtk_window_destroy(GTK_WINDOW(user_data));
}

void archterm_dialogs_show_help(GtkWindow *parent) {
    GtkWindow *window = GTK_WINDOW(gtk_window_new());
    gtk_window_set_title(window, "ArchTermnal Help");
    gtk_window_set_transient_for(window, parent);
    gtk_window_set_destroy_with_parent(window, TRUE);
    gtk_window_set_modal(window, TRUE);
    gtk_window_set_default_size(window, 520, 550);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_set_margin_top(root, 20);
    gtk_widget_set_margin_bottom(root, 18);
    gtk_widget_set_margin_start(root, 22);
    gtk_widget_set_margin_end(root, 22);

    GtkWidget *title = gtk_label_new("Keyboard shortcuts");
    gtk_widget_add_css_class(title, "title-2");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(root), title);

    append_shortcut(GTK_BOX(root), "Ctrl+Shift+T", "Open a new tab");
    append_shortcut(GTK_BOX(root), "Ctrl+Shift+W", "Close the current tab");
    append_shortcut(GTK_BOX(root), "Ctrl+Shift+F", "Search terminal output");
    append_shortcut(GTK_BOX(root), "Ctrl+PageUp / PageDown", "Switch tabs");
    append_shortcut(GTK_BOX(root), "Alt+1..8 / Alt+9", "Select tab / last tab");
    append_shortcut(GTK_BOX(root), "Ctrl+Shift+C", "Copy selected text");
    append_shortcut(GTK_BOX(root), "Ctrl+Shift+V", "Paste from clipboard");
    append_shortcut(GTK_BOX(root), "Ctrl+Shift+A", "Select all terminal text");
    append_shortcut(GTK_BOX(root), "Ctrl+= / Ctrl+Keypad+", "Increase text size");
    append_shortcut(GTK_BOX(root), "Ctrl+-", "Decrease text size");
    append_shortcut(GTK_BOX(root), "Ctrl+0", "Reset text size");

    GtkWidget *features = gtk_label_new(
        "Right-click inside the terminal for Copy, Paste, Select All, and Find. "
        "Use the sun/moon button to switch between Dark and Light themes.");
    gtk_label_set_wrap(GTK_LABEL(features), TRUE);
    gtk_widget_set_halign(features, GTK_ALIGN_START);
    gtk_widget_add_css_class(features, "dim-label");
    gtk_box_append(GTK_BOX(root), features);

    GtkWidget *close = gtk_button_new_with_label("Close");
    gtk_widget_set_halign(close, GTK_ALIGN_END);
    g_signal_connect(close, "clicked", G_CALLBACK(on_help_close), window);
    gtk_box_append(GTK_BOX(root), close);
    gtk_window_set_child(window, root);
    gtk_window_present(window);
}

void archterm_dialogs_show_about(GtkWindow *parent) {
    GtkAboutDialog *dialog = GTK_ABOUT_DIALOG(gtk_about_dialog_new());
    const char *authors[] = {"Speeziq", NULL};

    gtk_about_dialog_set_program_name(dialog, "ArchTermnal");
    gtk_about_dialog_set_version(dialog, "0.1.0");
    gtk_about_dialog_set_comments(
        dialog,
        "A clean, keyboard-friendly terminal emulator for Arch Linux.\n\n"
        "Developer: Speeziq\n"
        "Discord: speeziq");
    gtk_about_dialog_set_copyright(dialog, "Developed by Speeziq");
    gtk_about_dialog_set_license_type(dialog, GTK_LICENSE_MIT_X11);
    gtk_about_dialog_set_website(dialog, "https://github.com/speeziq");
    gtk_about_dialog_set_website_label(dialog, "GitHub: github.com/speeziq");
    gtk_about_dialog_set_authors(dialog, authors);
    GtkIconTheme *icon_theme = gtk_icon_theme_get_for_display(
        gtk_widget_get_display(GTK_WIDGET(parent)));
    const char *logo_icon = gtk_icon_theme_has_icon(icon_theme, "archtermnal")
        ? "archtermnal"
        : "utilities-terminal-symbolic";
    gtk_about_dialog_set_logo_icon_name(dialog, logo_icon);
    gtk_window_set_transient_for(GTK_WINDOW(dialog), parent);
    gtk_window_set_destroy_with_parent(GTK_WINDOW(dialog), TRUE);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_present(GTK_WINDOW(dialog));
}
