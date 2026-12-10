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

#include <glib/gstdio.h>

#include <string.h>

const char *archterm_active_theme_css(int theme) {
    if (theme == 1) {
        return
            "window { background: #f5f7fa; color: #20242b; }"
            "window label { color: #20242b; }"
            "window label.dim-label { color: #687180; }"
            "headerbar { background: #f5f7fa; border-bottom: 1px solid #e1e6ed; "
            "box-shadow: none; min-height: 34px; color: #20242b; }"
            "headerbar label, headerbar button { color: #20242b; }"
            ".archterm-title { font-size: 13px; font-weight: 600; }"
            ".toolbar-button { border-radius: 6px; min-width: 23px; "
            "min-height: 23px; padding: 1px; color: #20242b; }"
            ".statusbar { color: #687180; background: #f5f7fa; "
            "border-top: 1px solid #e1e6ed; padding: 6px 10px; font-size: 11px; }"
            ".terminal-frame { border: 1px solid #dfe4ec; border-radius: 8px; "
            "background: #ffffff; }"
            "notebook > header { background: #edf0f5; border: 0; color: #20242b; "
            "border-bottom: 1px solid #e1e6ed; padding: 3px 8px; }"
            "notebook > header tab { padding: 3px 6px; margin: 2px; "
            "border-radius: 6px; color: #20242b; }"
            "notebook > header tab label { color: #20242b; font-size: 10px; }"
            "notebook > header tab button.tab-close { color: #505966; }"
            "notebook > header tab:checked { background: #ffffff; "
            "box-shadow: 0 1px 3px alpha(#20242b, 0.10); }"
            "notebook > header tab button.tab-close { min-width: 20px; "
            "min-height: 20px; padding: 1px; }"
            ".search-row { background: #edf0f5; padding: 5px 8px; color: #20242b; "
            "border: 1px solid #dfe4ec; border-radius: 8px; }"
            ".search-row entry { color: #20242b; font-size: 11px; }"
            ".search-row button { min-width: 23px; min-height: 23px; "
            "padding: 1px; border-radius: 6px; color: #20242b; }"
            ".help-shortcut { color: #3d4653; background: #e6eaf0; "
            "font-size: 11px; font-weight: 600; padding: 3px 6px; "
            "border-radius: 5px; }"
            "popover { border-radius: 8px; }";
    }

    return
        "window { background: #1c1c1f; color: #ececf0; }"
        "window label { color: #ececf0; }"
        "window label.dim-label { color: #a7a7ad; }"
        "headerbar { background: #1c1c1f; border-bottom: 1px solid #333337; "
        "box-shadow: none; min-height: 34px; color: #ececf0; }"
        "headerbar label, headerbar button { color: #ececf0; }"
        ".archterm-title { font-size: 13px; font-weight: 600; }"
        ".toolbar-button { border-radius: 6px; min-width: 23px; "
        "min-height: 23px; padding: 1px; color: #ececf0; }"
        ".statusbar { color: #a7a7ad; background: #1c1c1f; "
        "border-top: 1px solid #333337; padding: 6px 10px; font-size: 11px; }"
        ".terminal-frame { border: 1px solid #38383d; border-radius: 8px; "
        "background: #1c1c1f; }"
        "notebook > header { background: #222225; border: 0; color: #ececf0; "
        "border-bottom: 1px solid #333337; padding: 2px 6px; }"
        "notebook > header tab { padding: 3px 6px; margin: 2px; "
        "border-radius: 6px; color: #ececf0; }"
        "notebook > header tab label { color: #ececf0; font-size: 10px; }"
        "notebook > header tab button.tab-close { color: #c8c8cf; }"
        "notebook > header tab:checked { background: #303034; }"
        "notebook > header tab button.tab-close { min-width: 20px; "
        "min-height: 20px; padding: 1px; }"
        ".search-row { background: #222225; padding: 5px 8px; color: #ececf0; "
        "border: 1px solid #38383d; border-radius: 8px; }"
        ".search-row entry { color: #ececf0; font-size: 11px; }"
        ".search-row button { min-width: 23px; min-height: 23px; "
        "padding: 1px; border-radius: 6px; color: #ececf0; }"
        ".help-shortcut { color: #e6eaf0; background: #303034; "
        "font-size: 11px; font-weight: 600; padding: 3px 6px; "
        "border-radius: 5px; }"
        "popover { border-radius: 8px; }";
}

static void install_css(ArchTermApp *state) {
    state->css_provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string(state->css_provider,
                                      archterm_active_theme_css(state->theme));
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(state->css_provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

VteTerminal *archterm_active_terminal(ArchTermApp *state) {
    int page_number = gtk_notebook_get_current_page(state->notebook);
    if (page_number < 0) {
        return NULL;
    }

    GtkWidget *page = gtk_notebook_get_nth_page(state->notebook, page_number);
    return VTE_TERMINAL(g_object_get_data(G_OBJECT(page), "archterm-terminal"));
}

void archterm_update_status(ArchTermApp *state) {
    VteTerminal *terminal = archterm_active_terminal(state);
    if (terminal == NULL) {
        gtk_label_set_text(state->status_label, "No active session");
        return;
    }

    char *directory = archterm_terminal_get_working_directory(terminal);
    if (directory == NULL) {
        directory = g_strdup(g_get_home_dir());
    }

    const char *home = g_get_home_dir();
    gsize home_length = strlen(home);
    gboolean inside_home = g_str_equal(directory, home) ||
        (g_str_has_prefix(directory, home) &&
         (g_str_equal(home, "/") || directory[home_length] == '/'));
    const char *home_relative_path = g_str_equal(directory, home)
        ? ""
        : g_str_equal(home, "/")
            ? directory
            : directory + home_length;
    char *display_directory = inside_home
        ? g_strconcat("~", home_relative_path, NULL)
        : g_strdup(directory);
    const char *shell_name = strrchr(state->shell, '/');
    shell_name = shell_name != NULL ? shell_name + 1 : state->shell;
    int sessions = gtk_notebook_get_n_pages(state->notebook);
    char *status = g_strdup_printf("●  %s   ·   %s   ·   %d %s",
                                   shell_name, display_directory, sessions,
                                   sessions == 1 ? "session" : "sessions");
    gtk_label_set_text(state->status_label, status);
    g_free(status);
    g_free(display_directory);
    g_free(directory);
}

static void on_terminal_termprop_changed(VteTerminal *terminal,
                                         const char *property,
                                         gpointer user_data) {
    (void)terminal;
    if (g_str_equal(property, VTE_TERMPROP_CURRENT_DIRECTORY_URI)) {
        archterm_update_status(user_data);
    }
}

static void on_terminal_title_changed(VteTerminal *terminal,
                                      gpointer user_data) {
    ArchTermApp *state = user_data;
    GtkWidget *page = gtk_widget_get_parent(GTK_WIDGET(terminal));
    while (page != NULL && gtk_notebook_page_num(state->notebook, page) < 0) {
        page = gtk_widget_get_parent(page);
    }

    if (page != NULL) {
        GtkWidget *tab_label = g_object_get_data(G_OBJECT(page), "archterm-tab-title");
        const char *title = vte_terminal_get_termprop_string(
            terminal, VTE_TERMPROP_XTERM_TITLE, NULL);
        gtk_label_set_text(GTK_LABEL(tab_label),
                           title != NULL && *title != '\0' ? title : "Terminal");
    }
    if (terminal == archterm_active_terminal(state)) {
        archterm_update_status(state);
    }
}

static GtkWidget *find_terminal_page(ArchTermApp *state,
                                     VteTerminal *terminal) {
    GtkWidget *page = gtk_widget_get_parent(GTK_WIDGET(terminal));
    while (page != NULL && gtk_notebook_page_num(state->notebook, page) < 0) {
        page = gtk_widget_get_parent(page);
    }
    return page;
}

static void on_terminal_child_exited(VteTerminal *terminal, gint status,
                                     gpointer user_data) {
    (void)status;
    ArchTermApp *state = user_data;
    GtkWidget *page = find_terminal_page(state, terminal);
    if (page == NULL) {
        return;
    }

    if (gtk_notebook_get_n_pages(state->notebook) == 1) {
        g_application_quit(G_APPLICATION(state->application));
    } else {
        archterm_close_page(state, page);
    }
}

static void on_tab_close_clicked(GtkButton *button, gpointer user_data) {
    ArchTermApp *state = user_data;
    GtkWidget *page = g_object_get_data(G_OBJECT(button), "archterm-page");
    archterm_close_page(state, page);
}

void archterm_create_tab(ArchTermApp *state) {
    VteTerminal *current_terminal = archterm_active_terminal(state);
    char *working_directory = current_terminal != NULL
        ? archterm_terminal_get_working_directory(current_terminal)
        : NULL;
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *scroller = gtk_scrolled_window_new();
    VteTerminal *terminal = archterm_terminal_new(state->config, state->theme);
    GtkWidget *tab_label = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *tab_title = gtk_label_new("Terminal");
    GtkWidget *tab_close = gtk_button_new_from_icon_name(
        "window-close-symbolic");

    gtk_widget_set_hexpand(GTK_WIDGET(terminal), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(terminal), TRUE);
    gtk_widget_add_css_class(tab_close, "flat");
    gtk_widget_add_css_class(tab_close, "tab-close");
    gtk_widget_set_tooltip_text(tab_close, "Close tab");
    gtk_button_set_child(GTK_BUTTON(tab_close),
                         gtk_image_new_from_icon_name("window-close-symbolic"));
    gtk_box_append(GTK_BOX(tab_label), tab_title);
    gtk_box_append(GTK_BOX(tab_label), tab_close);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroller),
                                  GTK_WIDGET(terminal));
    gtk_box_append(GTK_BOX(page), scroller);
    gtk_notebook_append_page(state->notebook, page, tab_label);
    gtk_notebook_set_tab_reorderable(state->notebook, page, TRUE);
    g_object_set_data(G_OBJECT(page), "archterm-terminal", terminal);
    g_object_set_data(G_OBJECT(page), "archterm-tab-title", tab_title);
    g_object_set_data(G_OBJECT(tab_close), "archterm-page", page);
    g_signal_connect(tab_close, "clicked",
                     G_CALLBACK(on_tab_close_clicked), state);
    g_signal_connect(terminal, "window-title-changed",
                     G_CALLBACK(on_terminal_title_changed), state);
    g_signal_connect(terminal, "termprop-changed",
                     G_CALLBACK(on_terminal_termprop_changed), state);
    g_signal_connect(terminal, "child-exited",
                     G_CALLBACK(on_terminal_child_exited), state);

    gtk_widget_set_tooltip_text(tab_label, "Terminal session");
    gtk_notebook_set_current_page(state->notebook,
                                  gtk_notebook_page_num(state->notebook, page));
    archterm_update_status(state);
    gtk_widget_grab_focus(GTK_WIDGET(terminal));
    archterm_terminal_spawn(terminal, state->shell, working_directory,
                            &state->bash_rcfile);
    g_free(working_directory);
}

static void on_switch_page(GtkNotebook *notebook, GtkWidget *page,
                           guint page_number, gpointer user_data) {
    (void)notebook;
    (void)page;
    (void)page_number;
    ArchTermApp *state = user_data;
    archterm_update_status(state);
    archterm_actions_refresh_search(state);
    VteTerminal *terminal = archterm_active_terminal(state);
    if (terminal != NULL) {
        gtk_widget_grab_focus(GTK_WIDGET(terminal));
    }
}

void archterm_close_page(ArchTermApp *state, GtkWidget *page) {
    int page_number = page != NULL
        ? gtk_notebook_page_num(state->notebook, page)
        : gtk_notebook_get_current_page(state->notebook);
    if (page_number >= 0) {
        gtk_notebook_remove_page(state->notebook, page_number);
    }
    if (gtk_notebook_get_n_pages(state->notebook) == 0) {
        archterm_create_tab(state);
    } else {
        archterm_update_status(state);
    }
}

static gboolean has_running_command(ArchTermApp *state) {
    int page_count = gtk_notebook_get_n_pages(state->notebook);
    for (int page_number = 0; page_number < page_count; page_number++) {
        GtkWidget *page = gtk_notebook_get_nth_page(state->notebook, page_number);
        VteTerminal *terminal = g_object_get_data(
            G_OBJECT(page), "archterm-terminal");
        if (terminal != NULL &&
            archterm_terminal_has_running_command(terminal)) {
            return TRUE;
        }
    }
    return FALSE;
}

static void on_close_confirmation_response(GObject *source,
                                          GAsyncResult *result,
                                          gpointer user_data) {
    ArchTermApp *state = user_data;
    GError *error = NULL;
    int response = gtk_alert_dialog_choose_finish(
        GTK_ALERT_DIALOG(source), result, &error);
    state->close_confirmation_open = FALSE;
    if (error != NULL) {
        g_warning("Could not show close confirmation: %s", error->message);
        g_error_free(error);
        return;
    }

    if (response == 1) {
        gtk_window_destroy(GTK_WINDOW(state->window));
    }
}

static gboolean on_main_window_close_request(GtkWindow *window,
                                             gpointer user_data) {
    (void)window;
    ArchTermApp *state = user_data;
    if (state->close_confirmation_open) {
        return TRUE;
    }
    if (!has_running_command(state)) {
        return FALSE;
    }

    GtkAlertDialog *dialog = gtk_alert_dialog_new(
        "A foreground command is still running. Are you sure you want to close? Closing will terminate it.");
    const char *buttons[] = {"Cancel", "Close", NULL};
    gtk_alert_dialog_set_buttons(dialog, buttons);
    gtk_alert_dialog_set_cancel_button(dialog, 0);
    gtk_alert_dialog_set_default_button(dialog, 0);
    state->close_confirmation_open = TRUE;
    gtk_alert_dialog_choose(dialog, GTK_WINDOW(state->window), NULL,
                            on_close_confirmation_response, state);
    g_object_unref(dialog);
    return TRUE;
}

static GtkWidget *icon_button(const char *icon_name, const char *tooltip,
                              const char *action_name) {
    GtkWidget *button = gtk_button_new_from_icon_name(icon_name);
    gtk_widget_add_css_class(button, "toolbar-button");
    GtkWidget *icon = gtk_button_get_child(GTK_BUTTON(button));
    if (GTK_IS_IMAGE(icon)) {
        gtk_image_set_pixel_size(GTK_IMAGE(icon), 14);
    }
    gtk_widget_set_tooltip_text(button, tooltip);
    gtk_actionable_set_action_name(GTK_ACTIONABLE(button), action_name);
    return button;
}

static void on_activate(GtkApplication *application, gpointer user_data) {
    ArchTermApp *state = user_data;
    state->application = application;
    install_css(state);

    state->window = GTK_APPLICATION_WINDOW(
        gtk_application_window_new(application));
    g_signal_connect(state->window, "close-request",
                     G_CALLBACK(on_main_window_close_request), state);
    gtk_icon_theme_add_resource_path(
        gtk_icon_theme_get_for_display(gdk_display_get_default()),
        "/io/github/speeziq/archtermnal/icons");
    gtk_window_set_title(GTK_WINDOW(state->window), "ArchTermnal");
    gtk_window_set_icon_name(GTK_WINDOW(state->window), "archtermnal");
    gtk_window_set_default_size(GTK_WINDOW(state->window), 1100, 700);
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *header = gtk_header_bar_new();
    GtkWidget *title = gtk_label_new("ArchTermnal");
    gtk_widget_add_css_class(title, "archterm-title");
    gtk_header_bar_set_title_widget(GTK_HEADER_BAR(header), title);
    gtk_header_bar_set_show_title_buttons(GTK_HEADER_BAR(header), TRUE);

    GtkWidget *new_button = icon_button("tab-new-symbolic",
                                        "New tab  ·  Ctrl+Shift+T",
                                        "app.new-tab");
    GtkWidget *search_button = icon_button("system-search-symbolic",
                                           "Find in terminal  ·  Ctrl+Shift+F",
                                           "app.search");
    GtkWidget *help_button = archterm_actions_create_help_button();
    state->theme_button = gtk_button_new();
    state->theme_icon = gtk_image_new_from_icon_name(
        state->theme == 1
            ? "weather-clear-night-symbolic"
            : "weather-clear-symbolic");
    gtk_image_set_pixel_size(GTK_IMAGE(state->theme_icon), 14);
    gtk_widget_add_css_class(state->theme_button, "toolbar-button");
    gtk_button_set_child(GTK_BUTTON(state->theme_button), state->theme_icon);
    gtk_widget_set_tooltip_text(state->theme_button,
                                state->theme == 1
                                    ? "Switch to dark theme"
                                    : "Switch to light theme");
    gtk_actionable_set_action_name(GTK_ACTIONABLE(state->theme_button),
                                   "app.toggle-theme");
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header), new_button);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), help_button);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), search_button);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), state->theme_button);
    gtk_window_set_titlebar(GTK_WINDOW(state->window), header);

    gtk_box_append(GTK_BOX(root), archterm_actions_create_search_bar(state));
    state->notebook = GTK_NOTEBOOK(gtk_notebook_new());
    gtk_notebook_set_show_border(state->notebook, FALSE);
    gtk_notebook_set_show_tabs(state->notebook, TRUE);
    gtk_notebook_set_scrollable(state->notebook, TRUE);
    gtk_widget_set_hexpand(GTK_WIDGET(state->notebook), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(state->notebook), TRUE);

    GtkWidget *terminal_frame = gtk_frame_new(NULL);
    gtk_widget_add_css_class(terminal_frame, "terminal-frame");
    gtk_widget_set_hexpand(terminal_frame, TRUE);
    gtk_widget_set_vexpand(terminal_frame, TRUE);
    gtk_widget_set_margin_start(terminal_frame, 6);
    gtk_widget_set_margin_end(terminal_frame, 6);
    gtk_widget_set_margin_top(terminal_frame, 4);
    gtk_widget_set_margin_bottom(terminal_frame, 4);
    gtk_frame_set_child(GTK_FRAME(terminal_frame), GTK_WIDGET(state->notebook));
    gtk_box_append(GTK_BOX(root), terminal_frame);
    g_signal_connect(state->notebook, "switch-page",
                     G_CALLBACK(on_switch_page), state);

    GtkWidget *statusbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_add_css_class(statusbar, "statusbar");
    state->status_label = GTK_LABEL(gtk_label_new("Starting terminal…"));
    gtk_widget_set_halign(GTK_WIDGET(state->status_label), GTK_ALIGN_START);
    gtk_widget_set_hexpand(GTK_WIDGET(state->status_label), TRUE);
    gtk_box_append(GTK_BOX(statusbar), GTK_WIDGET(state->status_label));
    gtk_box_append(GTK_BOX(root), statusbar);

    gtk_window_set_child(GTK_WINDOW(state->window), root);
    archterm_actions_install(state);
    archterm_create_tab(state);
    gtk_window_present(GTK_WINDOW(state->window));
}

int archterm_ui_run(const ArchTermConfig *config) {
    if (config == NULL || config->font_family == NULL) {
        g_warning("ArchTermnal received an invalid configuration");
        return 1;
    }

    const char *shell = g_getenv("SHELL");
    if (shell == NULL || *shell == '\0') {
        shell = "/bin/bash";
    }

    ArchTermApp state = {
        .config = config,
        .shell = shell,
        .theme = config->theme,
    };
    GtkApplication *application = gtk_application_new(
        "io.github.speeziq.archtermnal", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(application, "activate", G_CALLBACK(on_activate), &state);

    char *argv[] = {NULL};
    int status = g_application_run(G_APPLICATION(application), 0, argv);
    if (state.bash_rcfile != NULL) {
        g_unlink(state.bash_rcfile);
        g_free(state.bash_rcfile);
    }
    if (state.css_provider != NULL) {
        g_object_unref(state.css_provider);
    }
    g_object_unref(application);
    return status;
}
