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

#include <string.h>

static void on_select_all(GSimpleAction *action, GVariant *parameter,
                          gpointer user_data) {
    (void)action;
    (void)parameter;
    VteTerminal *terminal = archterm_active_terminal(user_data);
    if (terminal != NULL) {
        vte_terminal_select_all(terminal);
    }
}

static void on_new_tab(GSimpleAction *action, GVariant *parameter,
                       gpointer user_data) {
    (void)action;
    (void)parameter;
    archterm_create_tab(user_data);
}

static void on_close_tab(GSimpleAction *action, GVariant *parameter,
                         gpointer user_data) {
    (void)action;
    (void)parameter;
    archterm_close_page(user_data, NULL);
}

static void on_next_tab(GSimpleAction *action, GVariant *parameter,
                        gpointer user_data) {
    (void)action;
    (void)parameter;
    ArchTermApp *state = user_data;
    int count = gtk_notebook_get_n_pages(state->notebook);
    int current = gtk_notebook_get_current_page(state->notebook);
    if (count > 1) {
        gtk_notebook_set_current_page(state->notebook, (current + 1) % count);
    }
}

static void on_previous_tab(GSimpleAction *action, GVariant *parameter,
                            gpointer user_data) {
    (void)action;
    (void)parameter;
    ArchTermApp *state = user_data;
    int count = gtk_notebook_get_n_pages(state->notebook);
    int current = gtk_notebook_get_current_page(state->notebook);
    if (count > 1) {
        gtk_notebook_set_current_page(state->notebook,
                                      (current + count - 1) % count);
    }
}

static void on_numbered_tab(GSimpleAction *action, GVariant *parameter,
                            gpointer user_data) {
    (void)parameter;
    ArchTermApp *state = user_data;
    const char *name = g_action_get_name(G_ACTION(action));
    const char *number_text = strrchr(name, '-');
    if (number_text == NULL || number_text[1] < '1' || number_text[1] > '9') {
        return;
    }

    int count = gtk_notebook_get_n_pages(state->notebook);
    int number = number_text[1] - '0';
    int page = number == 9 ? count - 1 : number - 1;
    if (page >= 0 && page < count) {
        gtk_notebook_set_current_page(state->notebook, page);
    }
}

static void on_toggle_theme(GSimpleAction *action, GVariant *parameter,
                            gpointer user_data) {
    (void)action;
    (void)parameter;
    ArchTermApp *state = user_data;
    state->theme = state->theme == 0 ? 1 : 0;
    if (archterm_config_save_theme(state->theme) != 0) {
        g_warning("Theme changed for this session but could not be saved");
    }
    gtk_css_provider_load_from_string(state->css_provider,
                                      archterm_active_theme_css(state->theme));

    int page_count = gtk_notebook_get_n_pages(state->notebook);
    for (int page_number = 0; page_number < page_count; page_number++) {
        GtkWidget *page = gtk_notebook_get_nth_page(state->notebook, page_number);
        VteTerminal *terminal = g_object_get_data(G_OBJECT(page), "archterm-terminal");
        archterm_terminal_set_theme(terminal, state->theme);
    }

    gboolean light_theme = state->theme == 1;
    gtk_image_set_from_icon_name(GTK_IMAGE(state->theme_icon),
                                 light_theme
                                     ? "weather-clear-night-symbolic"
                                     : "weather-clear-symbolic");
    gtk_widget_set_tooltip_text(state->theme_button,
                                light_theme
                                    ? "Switch to dark theme"
                                    : "Switch to light theme");
}

static void on_search_toggle(GSimpleAction *action, GVariant *parameter,
                             gpointer user_data) {
    (void)action;
    (void)parameter;
    ArchTermApp *state = user_data;
    gboolean reveal = !gtk_revealer_get_reveal_child(state->search_revealer);
    gtk_revealer_set_reveal_child(state->search_revealer, reveal);
    if (reveal) {
        gtk_widget_grab_focus(GTK_WIDGET(state->search_entry));
    } else {
        VteTerminal *terminal = archterm_active_terminal(state);
        if (terminal != NULL) {
            gtk_widget_grab_focus(GTK_WIDGET(terminal));
        }
    }
}

static void on_search_changed(GtkSearchEntry *entry, gpointer user_data) {
    ArchTermApp *state = user_data;
    VteTerminal *terminal = archterm_active_terminal(state);
    const char *query = gtk_editable_get_text(GTK_EDITABLE(entry));
    if (terminal == NULL) {
        return;
    }

    if (query == NULL || *query == '\0') {
        vte_terminal_search_set_regex(terminal, NULL, 0);
        return;
    }

    char *escaped = g_regex_escape_string(query, -1);
    GError *error = NULL;
    VteRegex *regex = vte_regex_new_for_search(escaped, -1, 0, &error);
    g_free(escaped);
    if (regex == NULL) {
        g_warning("Could not prepare search: %s", error->message);
        g_clear_error(&error);
        return;
    }

    vte_terminal_search_set_regex(terminal, regex, 0);
    g_object_unref(regex);
    vte_terminal_search_find_next(terminal);
}

static void on_search_next(GtkButton *button, gpointer user_data) {
    (void)button;
    VteTerminal *terminal = archterm_active_terminal(user_data);
    if (terminal != NULL) {
        vte_terminal_search_find_next(terminal);
    }
}

static void on_search_previous(GtkButton *button, gpointer user_data) {
    (void)button;
    VteTerminal *terminal = archterm_active_terminal(user_data);
    if (terminal != NULL) {
        vte_terminal_search_find_previous(terminal);
    }
}

static void on_search_entry_activate(GtkSearchEntry *entry, gpointer user_data) {
    (void)entry;
    on_search_next(NULL, user_data);
}

static void on_search_close(GtkButton *button, gpointer user_data) {
    (void)button;
    on_search_toggle(NULL, NULL, user_data);
}

static void on_copy(GSimpleAction *action, GVariant *parameter,
                    gpointer user_data) {
    (void)action;
    (void)parameter;
    VteTerminal *terminal = archterm_active_terminal(user_data);
    if (terminal != NULL && vte_terminal_get_has_selection(terminal)) {
        vte_terminal_copy_clipboard_format(terminal, VTE_FORMAT_TEXT);
    }
}

static void on_paste(GSimpleAction *action, GVariant *parameter,
                     gpointer user_data) {
    (void)action;
    (void)parameter;
    VteTerminal *terminal = archterm_active_terminal(user_data);
    if (terminal != NULL) {
        vte_terminal_paste_clipboard(terminal);
    }
}

static void on_zoom_in(GSimpleAction *action, GVariant *parameter,
                       gpointer user_data) {
    (void)action;
    (void)parameter;
    VteTerminal *terminal = archterm_active_terminal(user_data);
    if (terminal != NULL) {
        double scale = vte_terminal_get_font_scale(terminal) * 1.1;
        vte_terminal_set_font_scale(terminal, CLAMP(scale, 0.6, 2.5));
    }
}

static void on_zoom_out(GSimpleAction *action, GVariant *parameter,
                        gpointer user_data) {
    (void)action;
    (void)parameter;
    VteTerminal *terminal = archterm_active_terminal(user_data);
    if (terminal != NULL) {
        double scale = vte_terminal_get_font_scale(terminal) / 1.1;
        vte_terminal_set_font_scale(terminal, CLAMP(scale, 0.6, 2.5));
    }
}

static void on_zoom_reset(GSimpleAction *action, GVariant *parameter,
                          gpointer user_data) {
    (void)action;
    (void)parameter;
    VteTerminal *terminal = archterm_active_terminal(user_data);
    if (terminal != NULL) {
        vte_terminal_set_font_scale(terminal, 1.0);
    }
}

static void on_show_help(GSimpleAction *action, GVariant *parameter,
                         gpointer user_data) {
    (void)action;
    (void)parameter;
    ArchTermApp *state = user_data;
    archterm_dialogs_show_help(GTK_WINDOW(state->window));
}

static void on_show_about(GSimpleAction *action, GVariant *parameter,
                          gpointer user_data) {
    (void)action;
    (void)parameter;
    ArchTermApp *state = user_data;
    archterm_dialogs_show_about(GTK_WINDOW(state->window));
}

static void add_action(ArchTermApp *state, const char *name,
                       GCallback callback, const char *accelerator) {
    GSimpleAction *action = g_simple_action_new(name, NULL);
    g_signal_connect(action, "activate", callback, state);
    g_action_map_add_action(G_ACTION_MAP(state->application), G_ACTION(action));
    g_object_unref(action);

    if (accelerator != NULL) {
        char *detailed_name = g_strconcat("app.", name, NULL);
        const char *accelerators[] = {accelerator, NULL};
        gtk_application_set_accels_for_action(state->application,
                                               detailed_name, accelerators);
        g_free(detailed_name);
    }
}

static void set_action_accelerators(ArchTermApp *state, const char *name,
                                    const char *const *accelerators) {
    char *detailed_name = g_strconcat("app.", name, NULL);
    gtk_application_set_accels_for_action(state->application, detailed_name,
                                           accelerators);
    g_free(detailed_name);
}

void archterm_actions_install(ArchTermApp *state) {
    add_action(state, "new-tab", G_CALLBACK(on_new_tab), "<Primary><Shift>t");
    add_action(state, "close-tab", G_CALLBACK(on_close_tab), "<Primary><Shift>w");
    add_action(state, "search", G_CALLBACK(on_search_toggle), "<Primary><Shift>f");
    add_action(state, "previous-tab", G_CALLBACK(on_previous_tab),
               "<Primary>Page_Up");
    add_action(state, "next-tab", G_CALLBACK(on_next_tab),
               "<Primary>Page_Down");
    add_action(state, "toggle-theme", G_CALLBACK(on_toggle_theme), NULL);
    add_action(state, "copy", G_CALLBACK(on_copy), "<Primary><Shift>c");
    add_action(state, "paste", G_CALLBACK(on_paste), "<Primary><Shift>v");
    add_action(state, "select-all", G_CALLBACK(on_select_all), "<Primary><Shift>a");
    add_action(state, "zoom-in", G_CALLBACK(on_zoom_in), "<Primary>plus");
    const char *zoom_in_accelerators[] = {
        "<Primary>plus", "<Primary>equal", "<Primary>KP_Add", NULL
    };
    set_action_accelerators(state, "zoom-in", zoom_in_accelerators);
    add_action(state, "zoom-out", G_CALLBACK(on_zoom_out), "<Primary>minus");
    add_action(state, "zoom-reset", G_CALLBACK(on_zoom_reset), "<Primary>0");
    add_action(state, "show-help", G_CALLBACK(on_show_help), NULL);
    add_action(state, "show-about", G_CALLBACK(on_show_about), NULL);

    for (int number = 1; number <= 9; number++) {
        char *name = g_strdup_printf("tab-%d", number);
        char *accelerator = g_strdup_printf("<Alt>%d", number);
        add_action(state, name, G_CALLBACK(on_numbered_tab), accelerator);
        g_free(accelerator);
        g_free(name);
    }
}

GtkWidget *archterm_actions_create_search_bar(ArchTermApp *state) {
    GtkWidget *search_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_add_css_class(search_row, "search-row");
    gtk_widget_set_margin_start(search_row, 8);
    gtk_widget_set_margin_end(search_row, 8);
    gtk_widget_set_margin_top(search_row, 6);
    gtk_widget_set_margin_bottom(search_row, 2);

    state->search_entry = GTK_SEARCH_ENTRY(gtk_search_entry_new());
    gtk_widget_set_hexpand(GTK_WIDGET(state->search_entry), TRUE);
    gtk_widget_set_size_request(GTK_WIDGET(state->search_entry), 220, -1);
    gtk_box_append(GTK_BOX(search_row), GTK_WIDGET(state->search_entry));

    GtkWidget *previous = gtk_button_new_from_icon_name("go-up-symbolic");
    GtkWidget *next = gtk_button_new_from_icon_name("go-down-symbolic");
    GtkWidget *close = gtk_button_new_from_icon_name("window-close-symbolic");
    gtk_widget_set_tooltip_text(previous, "Previous match");
    gtk_widget_set_tooltip_text(next, "Next match");
    gtk_widget_set_tooltip_text(close, "Close search");
    gtk_box_append(GTK_BOX(search_row), previous);
    gtk_box_append(GTK_BOX(search_row), next);
    gtk_box_append(GTK_BOX(search_row), close);

    state->search_revealer = GTK_REVEALER(gtk_revealer_new());
    gtk_revealer_set_transition_type(state->search_revealer,
                                     GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
    gtk_revealer_set_child(state->search_revealer, search_row);
    g_signal_connect(state->search_entry, "search-changed",
                     G_CALLBACK(on_search_changed), state);
    g_signal_connect(state->search_entry, "activate",
                     G_CALLBACK(on_search_entry_activate), state);
    g_signal_connect(previous, "clicked",
                     G_CALLBACK(on_search_previous), state);
    g_signal_connect(next, "clicked", G_CALLBACK(on_search_next), state);
    g_signal_connect(close, "clicked", G_CALLBACK(on_search_close), state);
    return GTK_WIDGET(state->search_revealer);
}

GtkWidget *archterm_actions_create_help_button(void) {
    GtkWidget *button = gtk_menu_button_new();
    gtk_menu_button_set_icon_name(GTK_MENU_BUTTON(button), "help-about-symbolic");
    gtk_widget_add_css_class(button, "toolbar-button");
    gtk_widget_set_tooltip_text(button, "Help and About");

    GtkWidget *icon = gtk_menu_button_get_child(GTK_MENU_BUTTON(button));
    if (GTK_IS_IMAGE(icon)) {
        gtk_image_set_pixel_size(GTK_IMAGE(icon), 14);
    }

    GMenu *menu = g_menu_new();
    g_menu_append(menu, "Keyboard Shortcuts", "app.show-help");
    g_menu_append(menu, "About ArchTermnal", "app.show-about");
    gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(button), G_MENU_MODEL(menu));
    g_object_unref(menu);
    return button;
}

void archterm_actions_refresh_search(ArchTermApp *state) {
    if (gtk_revealer_get_reveal_child(state->search_revealer)) {
        on_search_changed(state->search_entry, state);
    }
}
