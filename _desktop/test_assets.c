#define main desktop_main
#include "main.c"
#undef main
int main(int argc, char **argv)
{
    g_assert_cmpint(argc, ==, 2);
    g_autofree char *root = realpath(argv[1], NULL);
    g_assert_nonnull(root);
    site_root = root;
    g_autofree char *home = resolve_asset("/");
    g_autofree char *pathway = resolve_asset("/cs-pathway");
    g_autofree char *topics = resolve_asset("/topics/");
    g_autofree char *style = resolve_asset("/assets/css/style.css");
    g_assert_true(g_str_has_suffix(home, "/index.html"));
    g_assert_true(g_str_has_suffix(pathway, "/cs-pathway.html"));
    g_assert_true(g_str_has_suffix(topics, "/topics/index.html"));
    g_assert_true(g_str_has_suffix(style, "/assets/css/style.css"));
    g_assert_null(resolve_asset("/missing-page"));
    g_assert_null(resolve_asset("/../ocs-pages"));
    return 0;
}
