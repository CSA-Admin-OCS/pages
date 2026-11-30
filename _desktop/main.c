#define _XOPEN_SOURCE 700
#include <gtk/gtk.h>
#include <webkit/webkit.h>
#include <stdlib.h>
#include <string.h>

#define APP_ID "com.opencodingsociety.Pages"
#define APP_HOME "ocs-pages://app/"
#define LIVE_HOST "pages.opencodingsociety.com"

static char *site_root;

static gboolean is_inside_site(const char *path)
{
    return path && g_str_has_prefix(path, site_root) && path[strlen(site_root)] == '/';
}

static char *resolve_asset(const char *url_path)
{
    g_autofree char *path = g_build_filename(site_root, url_path, NULL);
    g_autofree char *canonical = g_canonicalize_filename(path, NULL);
    if (!is_inside_site(canonical) && !g_str_equal(canonical, site_root))
        return NULL;

    g_autofree char *index = g_build_filename(path, "index.html", NULL);
    g_autofree char *html = g_strconcat(path, ".html", NULL);
    const char *candidates[] = { path, index, html };
    for (guint i = 0; i < G_N_ELEMENTS(candidates); ++i) {
        g_autofree char *resolved = realpath(candidates[i], NULL);
        if (is_inside_site(resolved) && g_file_test(resolved, G_FILE_TEST_IS_REGULAR))
            return g_strdup(resolved);
    }
    return NULL;
}

static void load_asset(WebKitURISchemeRequest *request, gpointer unused)
{
    g_autoptr(GError) error = NULL;
    g_autoptr(GUri) uri = g_uri_parse(webkit_uri_scheme_request_get_uri(request), G_URI_FLAGS_NONE, &error);
    g_autofree char *asset = NULL;
    if (uri && g_strcmp0(g_uri_get_host(uri), "app") == 0)
        asset = resolve_asset(g_uri_get_path(uri));
    if (!asset) {
        if (!error)
            g_set_error_literal(&error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND, "This page is not bundled in OCS Pages.");
        webkit_uri_scheme_request_finish_error(request, error);
        return;
    }

    g_autoptr(GFile) file = g_file_new_for_path(asset);
    g_autoptr(GFileInputStream) stream = g_file_read(file, NULL, &error);
    if (!stream) {
        webkit_uri_scheme_request_finish_error(request, error);
        return;
    }
    g_autofree char *content_type = g_content_type_guess(asset, NULL, 0, NULL);
    g_autofree char *mime = g_content_type_get_mime_type(content_type);
    webkit_uri_scheme_request_finish(request, G_INPUT_STREAM(stream), -1, mime);
}

static gboolean decide_navigation(WebKitWebView *view, WebKitPolicyDecision *decision,
                                  WebKitPolicyDecisionType type, gpointer unused)
{
    if (type == WEBKIT_POLICY_DECISION_TYPE_RESPONSE)
        return FALSE;

    WebKitNavigationAction *action = webkit_navigation_policy_decision_get_navigation_action(
        WEBKIT_NAVIGATION_POLICY_DECISION(decision));
    const char *address = webkit_uri_request_get_uri(webkit_navigation_action_get_request(action));
    g_autoptr(GUri) uri = g_uri_parse(address, G_URI_FLAGS_ENCODED, NULL);
    const char *scheme = uri ? g_uri_get_scheme(uri) : NULL;

    if (g_strcmp0(scheme, "ocs-pages") == 0 && type == WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION)
        return FALSE;

    webkit_policy_decision_ignore(decision);
    if (g_strcmp0(scheme, "https") == 0 && g_strcmp0(g_uri_get_host(uri), LIVE_HOST) == 0) {
        g_autoptr(GUri) local = g_uri_build(G_URI_FLAGS_ENCODED, "ocs-pages", NULL, "app", -1,
            g_uri_get_path(uri), g_uri_get_query(uri), g_uri_get_fragment(uri));
        g_autofree char *local_address = g_uri_to_string(local);
        webkit_web_view_load_uri(view, local_address);
    } else if (g_strcmp0(scheme, "ocs-pages") == 0) {
        webkit_web_view_load_uri(view, address);
    } else if (g_strcmp0(scheme, "https") == 0 || g_strcmp0(scheme, "http") == 0 ||
               g_strcmp0(scheme, "mailto") == 0) {
        if (webkit_navigation_action_is_user_gesture(action)) {
            g_autoptr(GtkUriLauncher) launcher = gtk_uri_launcher_new(address);
            gtk_uri_launcher_launch(launcher, GTK_WINDOW(gtk_widget_get_root(GTK_WIDGET(view))), NULL, NULL, NULL);
        }
    }
    return TRUE;
}

static void add_navigation_button(GtkHeaderBar *bar, const char *icon, const char *label,
                                  GCallback callback, WebKitWebView *view)
{
    GtkWidget *button = gtk_button_new_from_icon_name(icon);
    gtk_widget_set_tooltip_text(button, label);
    g_signal_connect_swapped(button, "clicked", callback, view);
    gtk_header_bar_pack_start(bar, button);
}

static void go_home(WebKitWebView *view)
{
    webkit_web_view_load_uri(view, APP_HOME);
}

static void activate(GtkApplication *app, gpointer unused)
{
    GtkWindow *existing = gtk_application_get_active_window(app);
    if (existing) {
        gtk_window_present(existing);
        return;
    }

    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "OCS Pages");
    gtk_window_set_default_size(GTK_WINDOW(window), 1280, 860);

    WebKitWebView *view = WEBKIT_WEB_VIEW(webkit_web_view_new());
    WebKitWebContext *context = webkit_web_view_get_context(view);
    WebKitSecurityManager *security = webkit_web_context_get_security_manager(context);
    webkit_security_manager_register_uri_scheme_as_secure(security, "ocs-pages");
    webkit_security_manager_register_uri_scheme_as_cors_enabled(security, "ocs-pages");
    webkit_security_manager_register_uri_scheme_as_display_isolated(security, "ocs-pages");
    webkit_web_context_register_uri_scheme(context, "ocs-pages", load_asset, NULL, NULL);
    g_signal_connect(view, "decide-policy", G_CALLBACK(decide_navigation), NULL);
    gtk_window_set_child(GTK_WINDOW(window), GTK_WIDGET(view));

    GtkHeaderBar *bar = GTK_HEADER_BAR(gtk_header_bar_new());
    add_navigation_button(bar, "go-previous-symbolic", "Back", G_CALLBACK(webkit_web_view_go_back), view);
    add_navigation_button(bar, "go-next-symbolic", "Forward", G_CALLBACK(webkit_web_view_go_forward), view);
    add_navigation_button(bar, "view-refresh-symbolic", "Reload", G_CALLBACK(webkit_web_view_reload), view);
    add_navigation_button(bar, "go-home-symbolic", "Home", G_CALLBACK(go_home), view);
    gtk_window_set_titlebar(GTK_WINDOW(window), GTK_WIDGET(bar));
    gtk_window_present(GTK_WINDOW(window));
    go_home(view);
}

int main(int argc, char **argv)
{
    g_autofree char *executable = g_file_read_link("/proc/self/exe", NULL);
    g_autofree char *directory = executable ? g_path_get_dirname(executable) : NULL;
    g_autofree char *bundle = directory ? g_build_filename(directory, "site", NULL) : NULL;
    g_autofree char *resolved = bundle ? realpath(bundle, NULL) : NULL;
    if (!resolved) {
        g_printerr("OCS Pages: expected the bundled site directory next to the executable.\n");
        return EXIT_FAILURE;
    }
    site_root = resolved;
    g_set_prgname(APP_ID);
    g_set_application_name("OCS Pages");
    g_autoptr(GtkApplication) app = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    return g_application_run(G_APPLICATION(app), argc, argv);
}
