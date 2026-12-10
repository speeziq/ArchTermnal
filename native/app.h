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

#ifndef ARCHTERMNAL_APP_H
#define ARCHTERMNAL_APP_H

#include "archtermnal.h"

typedef struct {
    GtkApplication *application;
    GtkApplicationWindow *window;
    gboolean close_confirmation_open;
    GtkNotebook *notebook;
    GtkRevealer *search_revealer;
    GtkSearchEntry *search_entry;
    GtkLabel *status_label;
    GtkCssProvider *css_provider;
    GtkWidget *theme_icon;
    GtkWidget *theme_button;
    const ArchTermConfig *config;
    const char *shell;
    char *bash_rcfile;
    int theme;
} ArchTermApp;

const char *archterm_active_theme_css(int theme);
VteTerminal *archterm_active_terminal(ArchTermApp *state);
void archterm_update_status(ArchTermApp *state);
void archterm_create_tab(ArchTermApp *state);
void archterm_close_page(ArchTermApp *state, GtkWidget *page);

void archterm_actions_install(ArchTermApp *state);
GtkWidget *archterm_actions_create_search_bar(ArchTermApp *state);
GtkWidget *archterm_actions_create_help_button(void);
void archterm_actions_refresh_search(ArchTermApp *state);

VteTerminal *archterm_terminal_new(const ArchTermConfig *config, int theme);
void archterm_terminal_set_theme(VteTerminal *terminal, int theme);
char *archterm_terminal_get_working_directory(VteTerminal *terminal);
gboolean archterm_terminal_has_running_command(VteTerminal *terminal);
void archterm_terminal_spawn(VteTerminal *terminal, const char *shell,
                             const char *working_directory, char **bash_rcfile);

void archterm_dialogs_show_help(GtkWindow *parent);
void archterm_dialogs_show_about(GtkWindow *parent);

#endif
