#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <gtk/gtk.h>

#include <sqlite3/sqlite3.h>

#define MAX_RESULTS 50
#define DB_SUFFIX   "/.local/share/tuxiqoda/unicode.db"

typedef struct {
    GtkWidget *window;
    GtkWidget *entry;
    GtkWidget *listBox;
    sqlite3   *db;
} AppState;

static char *dbPath(void) {
    const char *home = getenv("HOME");
    if (!home || home[0] == '\0') return NULL;

    char *path = malloc(strlen(home) + strlen(DB_SUFFIX) + 1);
    if (!path) return NULL;

    sprintf(path, "%s%s", home, DB_SUFFIX);
    return path;
}

static void commitSelection(AppState *state, GtkListBoxRow *row) {
    gunichar cp = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(row), "codepoint"));
    char selectedChar[8] = {0};
    g_unichar_to_utf8(cp, selectedChar);

    // wl-copy stays alive as a subprocess and holds clipboard ownership
    // even after our window closes — plain GDK clipboard loses content on exit
    FILE *wlcopy = popen("wl-copy", "w");
    if (wlcopy) {
        fputs(selectedChar, wlcopy);
        pclose(wlcopy);
    }

    gtk_window_close(GTK_WINDOW(state->window));
}

static void onRowActivated(GtkListBox *listBox, GtkListBoxRow *row, gpointer userData) {
    (void)listBox;
    commitSelection(userData, row);
}

static const char *digitWord(char c) {
    switch (c) {
    case '0': return "zero";
    case '1': return "one";
    case '2': return "two";
    case '3': return "three";
    case '4': return "four";
    case '5': return "five";
    case '6': return "six";
    case '7': return "seven";
    case '8': return "eight";
    case '9': return "nine";
    default:  return NULL;
    }
}

// Build an FTS5 prefix query: "supersc 2" -> "supersc* two*"
// Single digits are expanded to their English word so "2" matches "TWO".
// Only alphanumeric and hyphen are kept — everything else is stripped.
static void buildFtsQuery(const char *input, char *out, size_t outSize) {
    out[0] = '\0';
    char *copy = strdup(input);
    char *tok = strtok(copy, " \t\n");
    int first = 1;
    size_t pos = 0;

    while (tok && pos < outSize - 4) {
        // Single digit → expand to word
        const char *word = NULL;
        if (tok[1] == '\0')
            word = digitWord(tok[0]);

        const char *emit = word ? word : tok;
        char safe[256];
        int j = 0;
        for (int i = 0; emit[i] && j < 254; i++) {
            char c = emit[i];
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-')
                safe[j++] = c;
        }
        safe[j] = '\0';

        if (j > 0) {
            if (!first) out[pos++] = ' ';
            size_t len = strlen(safe);
            if (pos + len + 2 >= outSize) break;
            memcpy(out + pos, safe, len);
            pos += len;
            out[pos++] = '*';
            out[pos]   = '\0';
            first = 0;
        }
        tok = strtok(NULL, " \t\n");
    }

    free(copy);
}

static void updateResults(AppState *state, const char *query) {
    GtkWidget *child;
    while ((child = gtk_widget_get_first_child(state->listBox)) != NULL)
        gtk_list_box_remove(GTK_LIST_BOX(state->listBox), child);

    if (!query || query[0] == '\0') return;

    char fts[512];
    buildFtsQuery(query, fts, sizeof(fts));
    if (fts[0] == '\0') return;

    sqlite3_stmt *stmt;
    const char *sql = "SELECT name, codepoint FROM chars WHERE chars MATCH ? ORDER BY rank LIMIT ?";
    if (sqlite3_prepare_v2(state->db, sql, -1, &stmt, NULL) != SQLITE_OK) return;
    sqlite3_bind_text(stmt, 1, fts, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, MAX_RESULTS);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *name = (const char *)sqlite3_column_text(stmt, 0);
        gunichar cp = (gunichar)sqlite3_column_int(stmt, 1);

        char chBuf[8] = {0};
        g_unichar_to_utf8(cp, chBuf);

        char label[512];
        snprintf(label, sizeof(label), "%s  %s", chBuf, name);

        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *lbl = gtk_label_new(label);
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
        gtk_widget_set_margin_start(lbl, 10);
        gtk_widget_set_margin_end(lbl, 10);
        gtk_widget_set_margin_top(lbl, 5);
        gtk_widget_set_margin_bottom(lbl, 5);
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), lbl);
        g_object_set_data(G_OBJECT(row), "codepoint", GUINT_TO_POINTER((guint)cp));
        gtk_list_box_append(GTK_LIST_BOX(state->listBox), row);
    }
    sqlite3_finalize(stmt);

    GtkListBoxRow *first = gtk_list_box_get_row_at_index(GTK_LIST_BOX(state->listBox), 0);
    if (first) gtk_list_box_select_row(GTK_LIST_BOX(state->listBox), first);
}

static void onSearchChanged(GtkEntry *entry, gpointer userData) {
    updateResults(userData, gtk_editable_get_text(GTK_EDITABLE(entry)));
}

static gboolean onKeyPressed(GtkEventControllerKey *ctrl, guint keyval,
                              guint keycode, GdkModifierType mods, gpointer userData) {
    (void)ctrl; (void)keycode; (void)mods;
    AppState *state = userData;

    if (keyval == GDK_KEY_Escape) {
        gtk_window_close(GTK_WINDOW(state->window));
        return TRUE;
    }

    if (keyval == GDK_KEY_Return || keyval == GDK_KEY_KP_Enter) {
        GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(state->listBox));
        if (row) commitSelection(state, row);
        return TRUE;
    }

    if (keyval == GDK_KEY_Down) {
        GtkListBoxRow *sel = gtk_list_box_get_selected_row(GTK_LIST_BOX(state->listBox));
        if (sel) {
            GtkListBoxRow *next = gtk_list_box_get_row_at_index(
                GTK_LIST_BOX(state->listBox), gtk_list_box_row_get_index(sel) + 1);
            if (next) gtk_list_box_select_row(GTK_LIST_BOX(state->listBox), next);
        }
        return TRUE;
    }

    if (keyval == GDK_KEY_Up) {
        GtkListBoxRow *sel = gtk_list_box_get_selected_row(GTK_LIST_BOX(state->listBox));
        if (sel) {
            int idx = gtk_list_box_row_get_index(sel);
            if (idx > 0) {
                GtkListBoxRow *prev = gtk_list_box_get_row_at_index(
                    GTK_LIST_BOX(state->listBox), idx - 1);
                if (prev) gtk_list_box_select_row(GTK_LIST_BOX(state->listBox), prev);
            }
        }
        return TRUE;
    }

    return FALSE;
}

static void onActivate(GtkApplication *app, gpointer userData) {
    AppState *state = userData;

    char *path = dbPath();
    if (!path) {
        g_printerr("Cannot determine database path: HOME is unset or memory allocation failed\n");
        g_application_quit(G_APPLICATION(app));
        return;
    }

    if (sqlite3_open(path, &state->db) != SQLITE_OK) {
        g_printerr("Cannot open database: %s\nRun: make db\n", path);
        free(path);
        g_application_quit(G_APPLICATION(app));
        return;
    }
    free(path);

    state->window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(state->window), "tuxiqoda");
    gtk_window_set_decorated(GTK_WINDOW(state->window), FALSE);
    gtk_window_set_default_size(GTK_WINDOW(state->window), 620, -1);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_window_set_child(GTK_WINDOW(state->window), box);

    state->entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(state->entry), "Search Unicode characters...");
    gtk_widget_set_margin_start(state->entry, 10);
    gtk_widget_set_margin_end(state->entry, 10);
    gtk_widget_set_margin_top(state->entry, 10);
    gtk_widget_set_margin_bottom(state->entry, 6);
    gtk_box_append(GTK_BOX(box), state->entry);
    g_signal_connect(state->entry, "changed", G_CALLBACK(onSearchChanged), state);

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scroll, -1, 320);
    gtk_box_append(GTK_BOX(box), scroll);

    state->listBox = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(state->listBox), GTK_SELECTION_SINGLE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), state->listBox);
    g_signal_connect(state->listBox, "row-activated", G_CALLBACK(onRowActivated), state);

    // Capture phase so we intercept keys before GtkEntry consumes them
    GtkEventController *keyCtrl = gtk_event_controller_key_new();
    gtk_event_controller_set_propagation_phase(keyCtrl, GTK_PHASE_CAPTURE);
    gtk_widget_add_controller(state->window, keyCtrl);
    g_signal_connect(keyCtrl, "key-pressed", G_CALLBACK(onKeyPressed), state);

    gtk_window_present(GTK_WINDOW(state->window));
    gtk_widget_grab_focus(state->entry);
}

int main(int argc, char **argv) {
    AppState state = {0};
    GtkApplication *app = gtk_application_new("com.tuxiqoda.app", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(onActivate), &state);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    if (state.db) sqlite3_close(state.db);
    return status;
}
