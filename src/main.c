/***********************************************************\
 * ######################## MIT License ########################
 * ######### Copyright (c) 2026 Mahmood Shakir Qasmi ###########
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT.
 * \***********************************************************/


#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <gio/gio.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

//#ifdef __FreeBSD__
#include <gtk/gtk.h>
#include <sys/wait.h>
#include <devinfo.h>
//#endif

#include "zimQuestReleaseInformation.h"

#define MAX_START_ATTEMPTS 5
#define STARTUP_TIMEOUT_MS 20000
#define POLL_INTERVAL_MS 200
#define RETRY_DELAY_MS 300

#define APP_NAME "zimQuest"

typedef enum {
    SERVER_STOPPED,
    SERVER_STARTING,
    SERVER_READY,
    SERVER_STOPPING
} ServerState;

typedef struct {
    GtkWidget *window;
    GtkWidget *status;
    WebKitWebView *web;

    GSubprocess *server;

    guint poll_id;
    guint retry_id;

    guint port;
    guint poll_attempts;
    guint launch_attempts;

    ServerState state;

    gboolean retry_when_stopped;

    char *program;
    char **archive_paths;
} App;

static App app;

static gboolean poll_server(gpointer unused);
static gboolean retry_start(gpointer unused);
static gboolean launch_server(void);
static void request_server_start(void);

static void set_status(const char *message) {
    if (app.status)
        gtk_label_set_text(GTK_LABEL(app.status), message);
}

static void remove_source(guint *source_id) {
    if (*source_id) {
        g_source_remove(*source_id);
        *source_id = 0;
    }
}

static void clear_pending_launch(void) {
    g_clear_pointer(&app.program, g_free);
    g_strfreev(app.archive_paths);
    app.archive_paths = NULL;
}

static gboolean has_pending_launch(void) {
    return app.program != NULL && app.archive_paths != NULL;
}

static void schedule_retry(void) {
    if (app.launch_attempts >= MAX_START_ATTEMPTS) {
        app.state = SERVER_STOPPED;
        app.retry_when_stopped = FALSE;
        app.port = 0;

        clear_pending_launch();

        set_status(
            "Could not start kiwix-serve after five attempts. "
            "Check the terminal output and selected archive."
        );

        return;
    }

    app.state = SERVER_STARTING;

    set_status("Server startup failed. Retrying…");

    remove_source(&app.retry_id);

    app.retry_id = g_timeout_add(
        RETRY_DELAY_MS,
        retry_start,
        NULL
    );
}

static guint choose_port(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0)
        return 0;

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;

    guint port = 0;

    if (bind(fd, (struct sockaddr *)&address, sizeof(address)) == 0) {
        socklen_t length = sizeof(address);

        if (getsockname(fd, (struct sockaddr *)&address, &length) == 0)
            port = ntohs(address.sin_port);
    }

    close(fd);

    return port;
}

static gboolean server_ready(void) {
    GSocketClient *client = g_socket_client_new();

    g_socket_client_set_enable_proxy(client, FALSE);
    g_socket_client_set_timeout(client, 1);

    GError *error = NULL;

    GSocketConnection *connection =
    g_socket_client_connect_to_host(
        client,
        "127.0.0.1",
        (guint16)app.port,
                                    NULL,
                                    &error
    );

    g_object_unref(client);

    if (!connection) {
        g_clear_error(&error);
        return FALSE;
    }

    GSocket *socket =
    g_socket_connection_get_socket(connection);

    g_socket_set_timeout(socket, 1);

    const char request[] =
    "GET / HTTP/1.0\r\n"
    "Host: 127.0.0.1\r\n"
    "Connection: close\r\n"
    "\r\n";

        gsize written = 0;

        gboolean sent = g_output_stream_write_all(
            g_io_stream_get_output_stream(G_IO_STREAM(connection)),
                                                  request,
                                                  sizeof(request) - 1,
                                                  &written,
                                                  NULL,
                                                  &error
        );

        if (!sent) {
            g_clear_error(&error);
            g_object_unref(connection);
            return FALSE;
        }

        GDataInputStream *input = g_data_input_stream_new(
            g_io_stream_get_input_stream(G_IO_STREAM(connection))
        );

        gsize length = 0;

        char *line = g_data_input_stream_read_line(
            input,
            &length,
            NULL,
            &error
        );

        gboolean ready = FALSE;

        if (line) {
            unsigned int status_code = 0;

            if (sscanf(line, "HTTP/%*u.%*u %u", &status_code) == 1 &&
                status_code == 200) {
                ready = TRUE;
                }
        }

        g_free(line);
        g_clear_error(&error);

        g_object_unref(input);
        g_object_unref(connection);

        return ready;
}

static void server_exited(
    GObject *source,
    GAsyncResult *result,
    gpointer user_data
) {
    (void)user_data;

    GSubprocess *process = G_SUBPROCESS(source);

    GError *error = NULL;

    gboolean waited = g_subprocess_wait_finish(
        process,
        result,
        &error
    );

    if (!waited && error) {
        g_warning("Could not wait for kiwix-serve: %s", error->message);
        g_clear_error(&error);
    }

    if (app.server != process)
        return;

    g_clear_object(&app.server);

    remove_source(&app.poll_id);

    app.port = 0;
    app.poll_attempts = 0;

    if (app.state == SERVER_STOPPING) {
        gboolean should_retry = app.retry_when_stopped;

        app.retry_when_stopped = FALSE;

        if (!has_pending_launch()) {
            app.state = SERVER_STOPPED;
            return;
        }

        if (should_retry) {
            schedule_retry();
        } else {
            app.state = SERVER_STARTING;
            launch_server();
        }

        return;
    }

    if (app.state == SERVER_STARTING) {
        schedule_retry();
        return;
    }

    if (app.state == SERVER_READY) {
        app.state = SERVER_STOPPED;
        clear_pending_launch();

        set_status("The local ZIM server has stopped.");
    }
}

static void stop_current_server(gboolean retry_after_exit) {
    remove_source(&app.poll_id);
    remove_source(&app.retry_id);

    app.retry_when_stopped = retry_after_exit;

    if (!app.server) {
        app.port = 0;

        if (retry_after_exit)
            schedule_retry();
        else
            app.state = SERVER_STOPPED;

        return;
    }

    app.state = SERVER_STOPPING;

    (void)g_subprocess_force_exit(app.server);
}

static gboolean launch_server(void) {
    if (!has_pending_launch())
        return FALSE;

    if (app.server)
        return FALSE;

    if (app.launch_attempts >= MAX_START_ATTEMPTS) {
        schedule_retry();
        return FALSE;
    }

    app.launch_attempts++;

    app.port = choose_port();

    if (!app.port) {
        schedule_retry();
        return FALSE;
    }

    GPtrArray *args = g_ptr_array_new_with_free_func(g_free);

    g_ptr_array_add(args, g_strdup(app.program));
    g_ptr_array_add(args, g_strdup("--address=127.0.0.1"));

    g_ptr_array_add(
        args,
        g_strdup_printf("--port=%u", app.port)
    );

    g_ptr_array_add(args, g_strdup("--threads=4"));

    for (guint i = 0; app.archive_paths[i]; i++) {
        g_ptr_array_add(
            args,
            g_strdup(app.archive_paths[i])
        );
    }

    g_ptr_array_add(args, NULL);

    GError *error = NULL;

    GSubprocessLauncher *launcher =
    g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDOUT_SILENCE
    );

    app.server = g_subprocess_launcher_spawnv(
        launcher,
        (const gchar * const *)args->pdata,
                                              &error
    );

    g_object_unref(launcher);
    g_ptr_array_unref(args);

    if (!app.server) {
        if (error) {
            g_warning(
                "Could not start kiwix-serve: %s",
                error->message
            );

            g_clear_error(&error);
        }

        app.port = 0;
        schedule_retry();

        return FALSE;
    }

    app.state = SERVER_STARTING;
    app.poll_attempts = 0;

    g_subprocess_wait_async(
        app.server,
        NULL,
        server_exited,
        NULL
    );

    app.poll_id = g_timeout_add(
        POLL_INTERVAL_MS,
        poll_server,
        NULL
    );

    set_status("Starting local ZIM server…");

    return TRUE;
}

static gboolean retry_start(gpointer unused) {
    (void)unused;

    app.retry_id = 0;

    if (app.state != SERVER_STARTING)
        return G_SOURCE_REMOVE;

    if (app.server)
        return G_SOURCE_REMOVE;

    if (!has_pending_launch()) {
        app.state = SERVER_STOPPED;
        return G_SOURCE_REMOVE;
    }

    launch_server();

    return G_SOURCE_REMOVE;
}

static gboolean poll_server(gpointer unused) {
    (void)unused;

    if (app.state != SERVER_STARTING || !app.server) {
        app.poll_id = 0;
        return G_SOURCE_REMOVE;
    }

    if (server_ready()) {
        app.poll_id = 0;

        app.state = SERVER_READY;
        app.poll_attempts = 0;

        char *url = g_strdup_printf(
            "http://127.0.0.1:%u/",
            app.port
        );

        webkit_web_view_load_uri(app.web, url);

        g_free(url);

        clear_pending_launch();

        set_status("Reading offline ZIM content");

        return G_SOURCE_REMOVE;
    }

    app.poll_attempts++;

    if (app.poll_attempts * POLL_INTERVAL_MS >= STARTUP_TIMEOUT_MS) {
        app.poll_id = 0;

        set_status("Server startup timed out. Trying another port…");

        stop_current_server(TRUE);

        return G_SOURCE_REMOVE;
    }

    return G_SOURCE_CONTINUE;
}

static void request_server_start(void) {
    remove_source(&app.retry_id);
    remove_source(&app.poll_id);

    app.launch_attempts = 0;
    app.poll_attempts = 0;
    app.retry_when_stopped = FALSE;

    if (app.server) {
        app.state = SERVER_STOPPING;

        set_status("Stopping previous ZIM server…");

        (void)g_subprocess_force_exit(app.server);

        return;
    }

    app.state = SERVER_STARTING;

    launch_server();
}

static void open_archives(GtkWidget *unused, gpointer user_data) {
    (void)unused;
    (void)user_data;

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Open ZIM archive(s)",
                                                    GTK_WINDOW(app.window),
                                                    GTK_FILE_CHOOSER_ACTION_OPEN,
                                                    "_Cancel",
                                                    GTK_RESPONSE_CANCEL,
                                                    "_Open",
                                                    GTK_RESPONSE_ACCEPT,
                                                    NULL
    );

    gtk_file_chooser_set_select_multiple(
        GTK_FILE_CHOOSER(dialog),
                                         TRUE
    );

    gtk_file_chooser_set_local_only(
        GTK_FILE_CHOOSER(dialog),
                                    TRUE
    );

    GtkFileFilter *filter = gtk_file_filter_new();

    gtk_file_filter_set_name(filter, "ZIM archives (*.zim)");
    gtk_file_filter_add_pattern(filter, "*.zim");

    gtk_file_chooser_add_filter(
        GTK_FILE_CHOOSER(dialog),
                                filter
    );

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        GSList *files =
        gtk_file_chooser_get_filenames(GTK_FILE_CHOOSER(dialog));

        if (files) {
            char *program = g_find_program_in_path("kiwix-serve");

            if (!program) {
                set_status(
                    "kiwix-serve was not found in PATH. "
                    "Install kiwix-tools."
                );
            } else {
                clear_pending_launch();

                app.program = program;

                app.archive_paths = g_new0(
                    char *,
                    g_slist_length(files) + 1
                );

                guint i = 0;

                for (GSList *it = files; it; it = it->next) {
                    app.archive_paths[i++] =
                    g_strdup((const char *)it->data);
                }

                request_server_start();
            }
        }

        g_slist_free_full(files, g_free);
    }

    gtk_widget_destroy(dialog);
}

static void go_back(GtkWidget *unused, gpointer data) {
    (void)unused;

    WebKitWebView *web = WEBKIT_WEB_VIEW(data);

    if (webkit_web_view_can_go_back(web))
        webkit_web_view_go_back(web);
}

static void go_forward(GtkWidget *unused, gpointer data) {
    (void)unused;

    WebKitWebView *web = WEBKIT_WEB_VIEW(data);

    if (webkit_web_view_can_go_forward(web))
        webkit_web_view_go_forward(web);
}

static void go_home(GtkWidget *unused, gpointer data) {
    (void)unused;
    (void)data;

    if (app.state == SERVER_READY && app.port) {
        char *url = g_strdup_printf(
            "http://127.0.0.1:%u/",
            app.port
        );

        webkit_web_view_load_uri(app.web, url);

        g_free(url);
    }
}

static void reload_page(GtkWidget *unused, gpointer data) {
    (void)unused;

    webkit_web_view_reload(WEBKIT_WEB_VIEW(data));
}

// Small helper to close the window on button press (GTK 3 style)
static void close_dialog_callback(GtkDialog *dialog, int response_id, gpointer user_data) {
    (void)response_id;
    (void)user_data;

    // In GTK 3, widgets (including windows) are destroyed with this function:
    gtk_widget_destroy(GTK_WIDGET(dialog));
}

static void about_dialog(GtkWidget *unused, gpointer data) {
    (void)unused;
    (void)data;

    GtkWidget *about = gtk_about_dialog_new();

    /* About Icon */
    GdkPixbuf *about_logo = gdk_pixbuf_new_from_resource_at_scale(
        "/org/zimquest/app/icons/icon.png",
        100,
        100,
        TRUE,
        NULL
    );

    if (about_logo) {
        gtk_about_dialog_set_logo(
            GTK_ABOUT_DIALOG(about),
                                  about_logo
        );

        g_object_unref(about_logo);
    }
    ////END ABOUT ICON


    gtk_about_dialog_set_program_name(GTK_ABOUT_DIALOG(about), APP_NAME);
    gtk_about_dialog_set_version(GTK_ABOUT_DIALOG(about), zimQuestReleaseNumber);
    gtk_about_dialog_set_comments(GTK_ABOUT_DIALOG(about), "Designed and written by Mahmood Shakir Qasmi\nCopyright (c) 2026 Mahmood Shakir Qasmi\nLicensed under the MIT License.\nKindy retain this original attribution in all future versions.");

    // Connect the response signal to destroy the widget
    g_signal_connect(about, "response", G_CALLBACK(close_dialog_callback), NULL);

    // In GTK 3, you display windows using gtk_widget_show instead of gtk_window_present
    gtk_widget_show(about);
}


static void load_changed(
    WebKitWebView *web,
    WebKitLoadEvent event,
    gpointer data
) {
    (void)web;
    (void)data;

    if (event == WEBKIT_LOAD_STARTED)
        set_status("Loading…");
    else if (event == WEBKIT_LOAD_FINISHED)
        set_status("Ready");
}

static gboolean on_delete(
    GtkWidget *widget,
    GdkEvent *event,
    gpointer data
) {
    (void)widget;
    (void)event;
    (void)data;

    remove_source(&app.poll_id);
    remove_source(&app.retry_id);

    clear_pending_launch();

    app.retry_when_stopped = FALSE;
    app.state = SERVER_STOPPING;

    if (app.server) {
        GSubprocess *server = app.server;

        app.server = NULL;

        (void)g_subprocess_force_exit(server);
        g_object_unref(server);
    }

    app.port = 0;

    return FALSE;
}

static GtkWidget *button(
    const char *label,
    GCallback callback,
    gpointer data
) {
    GtkWidget *b = gtk_button_new_with_label(label);

    g_signal_connect(
        b,
        "clicked",
        callback,
        data
    );

    return b;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);

    app.state = SERVER_STOPPED;

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);

    /* Application icon */
    GError *icon_error = NULL;

    GdkPixbuf *app_icon = gdk_pixbuf_new_from_resource(
        "/org/zimquest/app/icons/icon.png",
        &icon_error
    );

    if (app_icon) {
        gtk_window_set_icon(
            GTK_WINDOW(app.window),
                            app_icon
        );

        g_object_unref(app_icon);
    } else {
        g_warning("Unable to load application icon: %s",
                  icon_error->message);

        g_error_free(icon_error);
    }
    ////End Application icon////

    gtk_window_set_title(GTK_WINDOW(app.window), APP_NAME);
    gtk_window_set_default_size(GTK_WINDOW(app.window), 1180, 800);
    gtk_window_set_position(
        GTK_WINDOW(app.window),
                            GTK_WIN_POS_CENTER
    );

    GtkWidget *header = gtk_header_bar_new();

    gtk_header_bar_set_title(GTK_HEADER_BAR(header), APP_NAME);
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(header), TRUE);

    gtk_window_set_titlebar(GTK_WINDOW(app.window), header);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    app.web = WEBKIT_WEB_VIEW(webkit_web_view_new());

    gtk_widget_set_hexpand(GTK_WIDGET(app.web), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(app.web), TRUE);

    g_signal_connect(
        app.web,
        "load-changed",
        G_CALLBACK(load_changed),
                     NULL
    );

    gtk_header_bar_pack_start(
        GTK_HEADER_BAR(header),
                              button("Open ZIM…", G_CALLBACK(open_archives), NULL)
    );

    gtk_header_bar_pack_start(
        GTK_HEADER_BAR(header),
                              button("Back", G_CALLBACK(go_back), app.web)
    );

    gtk_header_bar_pack_start(
        GTK_HEADER_BAR(header),
                              button("Forward", G_CALLBACK(go_forward), app.web)
    );

    gtk_header_bar_pack_start(
        GTK_HEADER_BAR(header),
                              button("Home", G_CALLBACK(go_home), NULL)
    );

    gtk_header_bar_pack_start(
        GTK_HEADER_BAR(header),
                              button("Reload", G_CALLBACK(reload_page), app.web)
    );

    gtk_header_bar_pack_end(
        GTK_HEADER_BAR(header),
                            button("About", G_CALLBACK(about_dialog), NULL) // Works perfectly!
    );

    gtk_box_pack_start(
        GTK_BOX(root),
                       GTK_WIDGET(app.web),
                       TRUE,
                       TRUE,
                       0
    );

    app.status = gtk_label_new(
        "Open one or more .zim files to begin."
    );

    gtk_widget_set_halign(app.status, GTK_ALIGN_START);
    gtk_widget_set_margin_start(app.status, 8);
    gtk_widget_set_margin_top(app.status, 5);
    gtk_widget_set_margin_bottom(app.status, 5);

    gtk_box_pack_start(
        GTK_BOX(root),
                       app.status,
                       FALSE,
                       FALSE,
                       0
    );

    gtk_container_add(GTK_CONTAINER(app.window), root);

    g_signal_connect(
        app.window,
        "delete-event",
        G_CALLBACK(on_delete),
                     NULL
    );

    g_signal_connect(
        app.window,
        "destroy",
        G_CALLBACK(gtk_main_quit),
                     NULL
    );

    gtk_widget_show_all(app.window);

    gtk_main();

    remove_source(&app.poll_id);
    remove_source(&app.retry_id);

    clear_pending_launch();

    if (app.server) {
        GSubprocess *server = app.server;

        app.server = NULL;

        (void)g_subprocess_force_exit(server);
        g_object_unref(server);
    }

    return 0;
}
