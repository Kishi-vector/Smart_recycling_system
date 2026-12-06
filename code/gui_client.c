// Interface graphique GTK3 du centre de recyclage.
#include <stdio.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include <gtk/gtk.h>
#include "waste.c"
#include "network.c"

// états
static GtkWidget *win, *area, *stack;
static GtkWidget *id_entry, *login_msg;
static GtkWidget *lbl_name, *val_points, *val_co2, *val_rank, *val_trees;
static GtkWidget *lbl_board, *lbl_warn, *lbl_recent;
static GtkWidget *lbl_info, *bin_bar[NB_BINS];
static GtkWidget *lbl_admin, *admin_entry, *admin_msg;
static GtkWidget *dep_client, *dep_type, *dep_weight, *dep_msg, *log_view;

static station *net;
static waste queue;
static int me = -1;       // client connecté
static int sel_node = -1; // station cliquée
static route cur_route;
static int anim_seg = 0;
static double anim_t = 0, truck_x, truck_y;
static guint timer_id = 0;
static guint sim_id = 0;
static int deposits_loaded = 0; // deposits.txt lu une seule fois
static double truck_kg = 0;     // kg de la tournée
static GtkWidget *lbl_gw;       // texte des passerelles
static int gw_failed[NB_NODES]; // 1 = passerelle en panne
static GtkWidget *lbl_status;   // pastille du camion
static GtkCssProvider *css_prov;
static int dark_mode = 0;   // 1 = thème sombre
static int hover_node = -1; // station survolée
static double pulse = 0;    // phase des alertes
static guint pulse_id = 0;
static int gw_min = 0; // passerelles minimum (min_Gateway)

// style : palettes claire / sombre + feuille CSS
static const char *PALETTE_LIGHT =
    "@define-color app_bg #eef2f6; @define-color card_bg #ffffff; @define-color card_border #dde3ea;"
    "@define-color text_main #111827; @define-color text_dim #6b7280; @define-color accent #2e9e5b;"
    "@define-color accent_dark #17603a; @define-color track #e5e7eb; @define-color entry_bg #ffffff;";
static const char *PALETTE_DARK =
    "@define-color app_bg #0f1720; @define-color card_bg #18222e; @define-color card_border #263445;"
    "@define-color text_main #e5eaf0; @define-color text_dim #93a1b3; @define-color accent #3fbf7a;"
    "@define-color accent_dark #7ee0a8; @define-color track #2a3646; @define-color entry_bg #101923;";

static const char *CSS_BODY =
    "window { background-color: @app_bg; color: @text_main; }"
    ".card { background-color: @card_bg; border-radius: 14px; border: 1px solid @card_border;"
    "        padding: 14px; box-shadow: 0 2px 8px alpha(black, 0.10); }"
    ".header { background-image: linear-gradient(to right, #17603a, #2e9e5b); padding: 14px 20px; }"
    ".h-title { font-size: 22px; font-weight: bold; color: #ffffff; }"
    ".h-sub { font-size: 12px; color: #d8f3e3; }"
    ".pill { background-color: alpha(white, 0.22); border-radius: 14px; padding: 4px 14px;"
    "        color: #ffffff; font-weight: bold; }"
    ".title { font-size: 24px; font-weight: bold; color: @accent_dark; }"
    ".title2 { font-size: 17px; font-weight: bold; }"
    ".caption { font-size: 11px; color: @text_dim; }"
    ".metric { font-size: 26px; font-weight: bold; }"
    ".m-points { border-left: 6px solid #2e9e5b; }"
    ".m-co2 { border-left: 6px solid #2f80ed; }"
    ".m-rank { border-left: 6px solid #f2994a; }"
    ".m-trees { border-left: 6px solid #14b8a6; }"
    "button { border-radius: 10px; padding: 8px 16px; background-image: none; background-color: @track;"
    "         color: @text_main; border: 1px solid @card_border; transition: all 150ms ease-in-out; }"
    "button:hover { background-color: shade(@track, 0.92); }"
    "button:active { opacity: 0.8; }"
    "button.primary { background-image: linear-gradient(to bottom, #3fbf7a, #2e9e5b); color: #ffffff; border: none; }"
    "button.primary:hover { background-image: linear-gradient(to bottom, #35ad6c, #25834a); }"
    "button.danger { background-image: linear-gradient(to bottom, #ef4444, #dc2626); color: #ffffff; border: none; }"
    "button.danger:hover { background-image: linear-gradient(to bottom, #dc3535, #b91c1c); }"
    "button.ghost { background-image: none; background-color: alpha(white, 0.18); color: #ffffff;"
    "               border: 1px solid alpha(white, 0.55); }"
    "button.ghost:hover { background-color: alpha(white, 0.32); }"
    "button.ghost:checked { background-color: alpha(white, 0.40); }"
    "entry { border-radius: 10px; padding: 8px 12px; background-color: @entry_bg; color: @text_main;"
    "        border: 1px solid @card_border; transition: all 150ms ease-in-out; }"
    "entry:focus { border-color: @accent; box-shadow: 0 0 0 2px alpha(@accent, 0.35); }"
    "progressbar trough { min-height: 18px; border-radius: 9px; background-color: @track; border: none; }"
    "progressbar progress { min-height: 18px; border-radius: 9px; border: none;"
    "                       background-image: linear-gradient(to right, #3fbf7a, #2e9e5b); }"
    "progressbar.mid progress { background-image: linear-gradient(to right, #fbbf24, #f59e0b); }"
    "progressbar.full progress { background-image: linear-gradient(to right, #f87171, #dc2626); }"
    "progressbar text { font-size: 11px; font-weight: bold; }"
    "textview, textview text { background-color: @entry_bg; color: @text_main; }";

static void add_class(GtkWidget *w, const char *cls)
{
    gtk_style_context_add_class(gtk_widget_get_style_context(w), cls);
}

static void apply_theme(void)
{ // recharge la feuille de style
    char css[8000];
    snprintf(css, sizeof(css), "%s%s", dark_mode ? PALETTE_DARK : PALETTE_LIGHT, CSS_BODY);
    gtk_css_provider_load_from_data(css_prov, css, -1, NULL);
}

static void load_css(void)
{
    css_prov = gtk_css_provider_new();
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                              GTK_STYLE_PROVIDER(css_prov), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    apply_theme();
}

// journal en direct
static void log_event(const char *fmt, ...)
{
    char msg[300], line[340], ts[16];
    va_list ap;
    if (!log_view)
        return;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    time_t t = time(NULL);
    strftime(ts, sizeof(ts), "%H:%M:%S", localtime(&t));
    snprintf(line, sizeof(line), "[%s] %s\n", ts, msg);
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(log_view));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buf, &end);
    gtk_text_buffer_insert(buf, &end, line, -1);
    gtk_text_buffer_get_end_iter(buf, &end);
    GtkTextMark *mark = gtk_text_buffer_create_mark(buf, NULL, &end, FALSE);
    gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(log_view), mark, 0.0, FALSE, 0.0, 0.0);
    gtk_text_buffer_delete_mark(buf, mark);
}

static void set_status(const char *txt)
{ // pastille du bandeau
    if (lbl_status)
        gtk_label_set_text(GTK_LABEL(lbl_status), txt);
}

static void on_dark_toggle(GtkWidget *w, gpointer d)
{
    (void)d;
    dark_mode = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w));
    apply_theme();
    if (area)
        gtk_widget_queue_draw(area);
    log_event("Theme %s active.", dark_mode ? "sombre" : "clair");
}

// constructeurs de widgets
static GtkWidget *label(GtkWidget *box, const char *text, const char *cls)
{
    GtkWidget *l = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(l), 0);
    gtk_label_set_line_wrap(GTK_LABEL(l), TRUE);
    if (cls)
        add_class(l, cls);
    gtk_box_pack_start(GTK_BOX(box), l, FALSE, FALSE, 0);
    return l;
}

static GtkWidget *button(GtkWidget *box, const char *text, const char *cls, GCallback cb, gpointer data)
{
    GtkWidget *b = gtk_button_new_with_label(text);
    if (cls)
        add_class(b, cls);
    g_signal_connect(b, "clicked", cb, data);
    gtk_box_pack_start(GTK_BOX(box), b, TRUE, TRUE, 0);
    return b;
}

static GtkWidget *metric_card(const char *caption, GtkWidget **value, const char *accent)
{
    GtkWidget *b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    add_class(b, "card");
    add_class(b, accent);
    label(b, caption, "caption");
    *value = label(b, "-", "metric");
    return b;
}

static GtkWidget *text_card(GtkWidget *parent, const char *title, GtkWidget **body)
{
    GtkWidget *b = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    add_class(b, "card");
    label(b, title, "caption");
    *body = label(b, "", NULL);
    gtk_box_pack_start(GTK_BOX(parent), b, FALSE, FALSE, 0);
    return b;
}

// rafraîchissement de l'affichage
static int by_points(const void *a, const void *b)
{
    double pa = clients[*(const int *)a].points, pb = clients[*(const int *)b].points;
    return (pb > pa) - (pb < pa);
}

static void refresh_bins(void)
{
    for (int i = 0; i < NB_BINS; i++)
    {
        double f = bins[i].capacity_kg > 0 ? bins[i].current_kg / bins[i].capacity_kg : 0;
        char txt[64];
        if (f > 1)
            f = 1;
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bin_bar[i]), f);
        snprintf(txt, sizeof(txt), "%s  %.0f%%", bins[i].name, f * 100);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(bin_bar[i]), txt);
        GtkStyleContext *sc = gtk_widget_get_style_context(bin_bar[i]);
        gtk_style_context_remove_class(sc, "mid");
        gtk_style_context_remove_class(sc, "full");
        if (f >= 0.9)
            gtk_style_context_add_class(sc, "full");
        else if (f >= 0.6)
            gtk_style_context_add_class(sc, "mid");
    }
}

static void refresh(void)
{
    if (me < 0)
        return;
    Client *c = &clients[me];
    double co2 = client_co2(c);
    int order[MAX_CLIENTS], rank = 0;
    char txt[128], board[512] = "", warn[1024] = "", recent[512] = "", line[200];

    for (int i = 0; i < nb_clients; i++)
        order[i] = i;
    qsort(order, nb_clients, sizeof(int), by_points);
    for (int i = 0; i < nb_clients; i++)
    {
        if (order[i] == me)
            rank = i + 1;
        if (i >= 5)
            continue;
        snprintf(line, sizeof(line), "%d. %s   %.1f pts%s\n", i + 1, clients[order[i]].name,
                 clients[order[i]].points, order[i] == me ? "   (vous)" : "");
        g_strlcat(board, line, sizeof(board));
    }

    snprintf(txt, sizeof(txt), "%s  (id %d)", c->name, c->id);
    gtk_label_set_text(GTK_LABEL(lbl_name), txt);
    snprintf(txt, sizeof(txt), "%.1f", c->points);
    gtk_label_set_text(GTK_LABEL(val_points), txt);
    snprintf(txt, sizeof(txt), "%.1f kg", co2);
    gtk_label_set_text(GTK_LABEL(val_co2), txt);
    snprintf(txt, sizeof(txt), "%d / %d", rank, nb_clients);
    gtk_label_set_text(GTK_LABEL(val_rank), txt);
    snprintf(txt, sizeof(txt), "%.1f", co2 / TREE_KG_CO2);
    gtk_label_set_text(GTK_LABEL(val_trees), txt);
    gtk_label_set_text(GTK_LABEL(lbl_board), board);

    for (suspect *s = sus_log; s; s = s->next)
        if (s->d.client_id == c->id)
        {
            snprintf(line, sizeof(line), "Depot #%d (%s, %.1f kg) en attente : %s\n",
                     s->d.id, s->d.type, s->d.weight_kg, s->reason);
            g_strlcat(warn, line, sizeof(warn));
        }
    if (c->nb_trash >= MAX_DEPOSITS)
        g_strlcat(warn, "Votre historique de depots est plein.\n", sizeof(warn));
    gtk_label_set_text(GTK_LABEL(lbl_warn), *warn ? warn : "Aucune alerte.");

    for (int i = c->nb_trash - 1; i >= 0 && i >= c->nb_trash - 5; i--)
    {
        snprintf(line, sizeof(line), "%s   %s   %.1f kg\n", c->Trash[i].date, c->Trash[i].type, c->Trash[i].weight_kg);
        g_strlcat(recent, line, sizeof(recent));
    }
    gtk_label_set_text(GTK_LABEL(lbl_recent), *recent ? recent : "Aucun depot pour l'instant.");
}

static void refresh_admin(void)
{
    char txt[2048] = "", line[300];
    for (suspect *s = sus_log; s; s = s->next)
    {
        snprintf(line, sizeof(line), "Depot #%d, client %d : %s %.1f kg\n    raison : %s\n",
                 s->d.id, s->d.client_id, s->d.type, s->d.weight_kg, s->reason);
        g_strlcat(txt, line, sizeof(txt));
    }
    gtk_label_set_text(GTK_LABEL(lbl_admin), *txt ? txt : "Aucun depot en attente.");
}

// connexion / navigation
static void do_login(GtkWidget *w, gpointer reg)
{
    (void)w;
    int id = atoi(gtk_entry_get_text(GTK_ENTRY(id_entry)));
    int idx = id <= 0 ? -1 : (GPOINTER_TO_INT(reg) ? register_client(id) : find_client(id));
    if (idx < 0)
    {
        gtk_label_set_text(GTK_LABEL(login_msg),
                           GPOINTER_TO_INT(reg) ? "Impossible d'inscrire cet id." : "Id inconnu, inscrivez-vous d'abord.");
        return;
    }
    me = idx;
    char idtxt[16];
    snprintf(idtxt, sizeof(idtxt), "%d", clients[me].id);
    gtk_entry_set_text(GTK_ENTRY(dep_client), idtxt); // le formulaire cible ce client
    gtk_label_set_text(GTK_LABEL(login_msg), "");
    refresh();
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "client");
}

static void do_logout(GtkWidget *w, gpointer d)
{
    (void)w;
    (void)d;
    me = -1;
    gtk_entry_set_text(GTK_ENTRY(id_entry), "");
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "login");
}

static void go_admin(GtkWidget *w, gpointer d)
{
    (void)w;
