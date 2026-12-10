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

#define _DEFAULT_SOURCE

#include "app.h"

#include <glib/gstdio.h>

#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

void archterm_terminal_set_theme(VteTerminal *terminal, int theme) {
    GdkRGBA foreground;
    GdkRGBA background;
    GdkRGBA palette[16];
    static const char *dark_palette[] = {
        "#1c1c1f", "#ff7185", "#a6d9a2", "#e7c98a",
        "#89aee6", "#c39dde", "#83c7d4", "#c8c8cf",
        "#5b5b63", "#ff8798", "#b6e7b1", "#f2d69a",
        "#a0c1f0", "#d1afea", "#9ad8e2", "#f0f0f3"
    };
    static const char *light_palette[] = {
        "#383a42", "#e45649", "#50a14f", "#c18401",
        "#4078f2", "#a626a4", "#0184bc", "#a0a1a7",
        "#696c77", "#e45649", "#50a14f", "#c18401",
        "#4078f2", "#a626a4", "#0184bc", "#202227"
    };
    gboolean light_theme = theme == 1;
    const char **selected = light_theme ? light_palette : dark_palette;

    gdk_rgba_parse(&foreground, light_theme ? "#202227" : "#ececf0");
    gdk_rgba_parse(&background, light_theme ? "#fafafa" : "#1c1c1f");
    for (guint index = 0; index < G_N_ELEMENTS(palette); index++) {
        gdk_rgba_parse(&palette[index], selected[index]);
    }

    vte_terminal_set_colors(terminal, &foreground, &background, palette,
                            G_N_ELEMENTS(palette));
}

char *archterm_terminal_get_working_directory(VteTerminal *terminal) {
    GUri *uri = vte_terminal_ref_termprop_uri(
        terminal, VTE_TERMPROP_CURRENT_DIRECTORY_URI);
    if (uri == NULL) {
        return NULL;
    }

    char *uri_string = g_uri_to_string(uri);
    char *directory = uri_string != NULL
        ? g_filename_from_uri(uri_string, NULL, NULL)
        : NULL;
    g_free(uri_string);
    g_uri_unref(uri);
    return directory;
}

gboolean archterm_terminal_has_running_command(VteTerminal *terminal) {
    GPid child_pid = GPOINTER_TO_INT(
        g_object_get_data(G_OBJECT(terminal), "archterm-child-pid"));
    VtePty *pty = vte_terminal_get_pty(terminal);
    if (child_pid <= 0 || pty == NULL) {
        return FALSE;
    }

    pid_t shell_group = getpgid((pid_t)child_pid);
    if (shell_group <= 0) {
        return FALSE;
    }

    int pty_fd = vte_pty_get_fd(pty);
    if (pty_fd < 0) {
        return TRUE;
    }
    pid_t foreground_group = tcgetpgrp(pty_fd);
    return foreground_group < 0 || shell_group != foreground_group;
}

static void on_terminal_context_menu(GtkGestureClick *gesture, gint press_count,
                                     double x, double y, gpointer user_data) {
    (void)press_count;
    VteTerminal *terminal = VTE_TERMINAL(user_data);
    GtkWidget *popover = g_object_get_data(
        G_OBJECT(terminal), "archterm-context-menu");

    if (popover == NULL) {
        GMenu *menu = g_menu_new();
        GMenu *actions = g_menu_new();
        g_menu_append(actions, "Copy", "app.copy");
        g_menu_append(actions, "Paste", "app.paste");
        g_menu_append(actions, "Select All", "app.select-all");
        g_menu_append_section(menu, NULL, G_MENU_MODEL(actions));
        g_menu_append(menu, "Find in Terminal", "app.search");
        popover = gtk_popover_menu_new_from_model(G_MENU_MODEL(menu));
        g_object_unref(actions);
        g_object_unref(menu);

        gtk_widget_set_parent(popover, GTK_WIDGET(terminal));
        g_object_set_data(G_OBJECT(terminal), "archterm-context-menu", popover);
    }

    GdkRectangle position = {
        .x = (int)x,
        .y = (int)y,
        .width = 1,
        .height = 1,
    };
    gtk_popover_set_pointing_to(GTK_POPOVER(popover), &position);
    gtk_widget_grab_focus(GTK_WIDGET(terminal));
    gtk_popover_popup(GTK_POPOVER(popover));
    gtk_gesture_set_state(GTK_GESTURE(gesture), GTK_EVENT_SEQUENCE_CLAIMED);
}

static void on_terminal_unrealize(GtkWidget *widget, gpointer user_data) {
    (void)user_data;
    GtkWidget *popover = g_object_get_data(
        G_OBJECT(widget), "archterm-context-menu");
    if (popover != NULL) {
        g_object_set_data(G_OBJECT(widget), "archterm-context-menu", NULL);
        gtk_widget_unparent(popover);
    }
}

VteTerminal *archterm_terminal_new(const ArchTermConfig *config, int theme) {
    VteTerminal *terminal = VTE_TERMINAL(vte_terminal_new());
    PangoFontDescription *font = pango_font_description_new();

    pango_font_description_set_family(font, config->font_family);
    pango_font_description_set_size(font,
                                    (int)(config->font_size * PANGO_SCALE));
    vte_terminal_set_font(terminal, font);
    pango_font_description_free(font);
    vte_terminal_set_scrollback_lines(terminal, config->scrollback_lines);
    vte_terminal_set_cursor_blink_mode(terminal, VTE_CURSOR_BLINK_ON);
    vte_terminal_set_allow_hyperlink(terminal, TRUE);
    vte_terminal_set_mouse_autohide(terminal, TRUE);
    vte_terminal_set_bold_is_bright(terminal, TRUE);
    vte_terminal_search_set_wrap_around(terminal, TRUE);
    archterm_terminal_set_theme(terminal, theme);

    GtkGesture *context_gesture = gtk_gesture_click_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(context_gesture),
                                  GDK_BUTTON_SECONDARY);
    gtk_event_controller_set_propagation_phase(
        GTK_EVENT_CONTROLLER(context_gesture), GTK_PHASE_CAPTURE);
    g_signal_connect(context_gesture, "pressed",
                     G_CALLBACK(on_terminal_context_menu), terminal);
    gtk_widget_add_controller(GTK_WIDGET(terminal),
                              GTK_EVENT_CONTROLLER(context_gesture));
    g_signal_connect(terminal, "unrealize",
                     G_CALLBACK(on_terminal_unrealize), NULL);

    return terminal;
}

static void on_spawn_complete(VteTerminal *terminal, GPid child_pid,
                              GError *error, gpointer user_data) {
    (void)user_data;
    if (error != NULL) {
        g_warning("Could not start shell: %s", error->message);
    } else if (child_pid > 0) {
        g_object_set_data(G_OBJECT(terminal), "archterm-child-pid",
                          GINT_TO_POINTER(child_pid));
    }
}

static void on_fish_spawn_complete(VteTerminal *terminal, GPid child_pid,
                                   GError *error, gpointer user_data) {
    on_spawn_complete(terminal, child_pid, error, NULL);
    g_free(user_data);
}

static char *create_bash_prompt_file(void) {
    static const char *prompt_file_contents =
        "if [ -r \"$HOME/.bashrc\" ]; then . \"$HOME/.bashrc\"; fi\n"
        "LS_COLORS=\"${LS_COLORS:+${LS_COLORS}:}di=38;5;39\"\n"
        "export LS_COLORS\n"
        "PS1='\\[\\e[38;5;39m\\]╭─ "
        "\\[\\e[1;38;5;15m\\]\\u"
        "\\[\\e[38;5;244m\\]@"
        "\\[\\e[38;5;39m\\]\\h"
        "\\[\\e[38;5;244m\\]  "
        "\\[\\e[1;38;5;15m\\]\\w"
        "\\[\\e[38;5;39m\\]  ❯ "
        "\\[\\e[0m\\]'\n";
    GError *error = NULL;
    char *path = NULL;
    int file = g_file_open_tmp("archtermnal-bashrc-XXXXXX", &path, &error);
    if (file < 0) {
        g_warning("Could not create custom Bash prompt: %s", error->message);
        g_clear_error(&error);
        return NULL;
    }

    gsize length = strlen(prompt_file_contents);
    gsize written = 0;
    while (written < length) {
        ssize_t result = write(file, prompt_file_contents + written,
                               length - written);
        if (result < 0 && errno == EINTR) {
            continue;
        }
        if (result <= 0) {
            g_warning("Could not write custom Bash prompt: %s",
                      g_strerror(errno));
            close(file);
            g_unlink(path);
            g_free(path);
            return NULL;
        }
        written += (gsize)result;
    }

    if (close(file) != 0) {
        g_warning("Could not close custom Bash prompt: %s", g_strerror(errno));
        g_unlink(path);
        g_free(path);
        return NULL;
    }
    return path;
}

void archterm_terminal_spawn(VteTerminal *terminal, const char *shell,
                             const char *working_directory,
                             char **bash_rcfile) {
    const char *shell_name = strrchr(shell, '/');
    shell_name = shell_name != NULL ? shell_name + 1 : shell;

    if (g_str_equal(shell_name, "fish")) {
        static char fish_prompt_init[] =
            "set -gx LS_COLORS \"$LS_COLORS:di=38;5;39\"\n"
            "function fish_prompt\n"
            "    set_color --bold brblue; printf '╭─ '\n"
            "    set_color --bold brwhite; printf '%s' $USER\n"
            "    set_color brblack; printf ' @ '\n"
            "    set_color '#00afff'; printf '%s' (prompt_hostname)\n"
            "    set_color normal; printf '  '\n"
            "    set_color --bold brwhite; printf '%s' (prompt_pwd)\n"
            "    set_color brblack; printf '  '\n"
            "    set_color '#00afff'\n"
            "    printf '❯ '; set_color normal\n"
            "end";
        char *init_option = g_strconcat("--init-command=", fish_prompt_init, NULL);
        char *argv[] = {(char *)shell, init_option, NULL};
        vte_terminal_spawn_async(terminal, VTE_PTY_DEFAULT, working_directory,
                                 argv, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL,
                                 -1, NULL, on_fish_spawn_complete, init_option);
        return;
    }

    if (g_str_equal(shell_name, "bash")) {
        if (*bash_rcfile == NULL) {
            *bash_rcfile = create_bash_prompt_file();
        }
        if (*bash_rcfile != NULL) {
            char *argv[] = {
                (char *)shell, "--rcfile", *bash_rcfile, "-i", NULL
            };
            vte_terminal_spawn_async(terminal, VTE_PTY_DEFAULT,
                                     working_directory, argv, NULL,
                                     G_SPAWN_DEFAULT, NULL, NULL, NULL, -1,
                                     NULL, on_spawn_complete, NULL);
            return;
        }
    }

    char *argv[] = {(char *)shell, NULL};
    vte_terminal_spawn_async(terminal, VTE_PTY_DEFAULT, working_directory,
                             argv, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL,
                             -1, NULL, on_spawn_complete, NULL);
}
