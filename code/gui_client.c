/* Interface graphique GTK3 du centre de recyclage.
 * Le back (waste.c, network.c, recycling.h) n'est PAS modifie : on les inclut comme avant.
 * Build : make gui_client   |   Lancer depuis data/ : ../gui_client
 */
#include <stdio.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include <gtk/gtk.h>
#include "waste.c"
#include "network.c"

/* ---------- etat de l'interface ---------- */
static GtkWidget *win, *area, *stack;
static GtkWidget *id_entry, *login_msg;
static GtkWidget *lbl_name, *val_points, *val_co2, *val_rank, *val_trees;
static GtkWidget *lbl_board, *lbl_warn, *lbl_recent;
static GtkWidget *lbl_info, *bin_bar[NB_BINS];
static GtkWidget *lbl_admin, *admin_entry, *admin_msg;
static GtkWidget *dep_client, *dep_type, *dep_weight, *dep_msg, *log_view;

static station *net;
static waste queue;
static int me = -1;       /* index du client connecte, -1 = personne */
static int sel_node = -1; /* station cliquee sur la carte */
static route cur_route;
static int anim_seg = 0;
static double anim_t = 0, truck_x, truck_y;
static guint timer_id = 0;
static guint sim_id = 0;        /* timer du simulateur de capteurs */
static int deposits_loaded = 0; /* deposits.txt n'est lu qu'une fois */
static double truck_kg = 0;     /* kg ramenes par la tournee en cours */
static GtkWidget *lbl_gw;       /* texte sous la carte : passerelles */
static int gw_failed[NB_NODES]; /* 1 = passerelle de cette station en panne */
static GtkWidget *lbl_status;   /* pastille "Camion : ..." dans le bandeau */
static GtkCssProvider *css_prov;
static int dark_mode = 0;   /* 1 = theme sombre */
static int hover_node = -1; /* station survolee par la souris */
static double pulse = 0;    /* phase de l'animation des alertes */
static guint pulse_id = 0;
static int gw_min = 0; /* nombre minimum de passerelles (resultat de min_Gateway) */

/* ---------- style (CSS GTK) : palette claire / sombre + feuille de style ---------- */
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
{ /* recharge la feuille de style (clair ou sombre) */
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

/* ---------- journal en direct ---------- */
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
{ /* pastille du bandeau */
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

/* ---------- petits constructeurs de widgets ---------- */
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

/* ---------- rafraichissement des donnees affichees ---------- */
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

/* ---------- connexion / navigation ---------- */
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
    gtk_entry_set_text(GTK_ENTRY(dep_client), idtxt); /* le formulaire de depot cible ce client */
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
    (void)d;
    refresh_admin();
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "admin");
}

static void admin_action(GtkWidget *w, gpointer approve)
{
    (void)w;
    int id = atoi(gtk_entry_get_text(GTK_ENTRY(admin_entry)));
    int ok = GPOINTER_TO_INT(approve) ? approve_suspect(id) : reject_suspect(id);
    log_event("Admin : depot #%d %s.", id, !ok ? "introuvable" : (GPOINTER_TO_INT(approve) ? "approuve" : "rejete"));
    if (GPOINTER_TO_INT(approve))
        gtk_label_set_text(GTK_LABEL(admin_msg), ok ? "Depot approuve." : "Introuvable ou bac plein.");
    else
        gtk_label_set_text(GTK_LABEL(admin_msg), ok ? "Depot rejete." : "Introuvable.");
    refresh_admin();
    refresh_bins();
    refresh();
}

/* ---------- passerelles : couverture, pannes, compteur ---------- */
static station *find_parent(station *root, station *x)
{
    if (!root)
        return NULL;
    if (root->left == x || root->right == x)
        return root;
    station *l = find_parent(root->left, x);
    return l ? l : find_parent(root->right, x);
}

/* stations dont la passerelle couvre la station n : elle-meme, son parent, ses deux fils */
static int covered_by(int n, int by[])
{
    int k = 0;
    station *st = station_by_id[n];
    station *par = find_parent(net, st);
    if (has_Gateaway(st))
        by[k++] = n;
    if (par && has_Gateaway(par))
        by[k++] = par->id;
    if (st->left && has_Gateaway(st->left))
        by[k++] = st->left->id;
    if (st->right && has_Gateaway(st->right))
        by[k++] = st->right->id;
    return k;
}

static int station_has_signal(int n)
{
    int by[NB_NODES];
    return covered_by(n, by) > 0;
}

static void gw_text(int n, char *out, size_t sz)
{
    int by[NB_NODES], k = covered_by(n, by);
    if (k == 0)
    {
        snprintf(out, sz, "SANS SIGNAL : aucune passerelle proche");
        return;
    }
    snprintf(out, sz, "couverte par ");
    for (int i = 0; i < k; i++)
    {
        char part[64];
        if (by[i] == n)
            snprintf(part, sizeof(part), "%ssa propre passerelle", i ? ", " : "");
        else
            snprintf(part, sizeof(part), "%sla passerelle de la station %d", i ? ", " : "", by[i]);
        g_strlcat(out, part, sz);
    }
}

static void show_station_info(int n)
{ /* texte sous la carte quand on clique une station */
    char txt[300], gw[200];
    if (n == 0)
    {
        snprintf(txt, sizeof(txt), "Depot du camion");
    }
    else
    {
        gw_text(n, gw, sizeof(gw));
        snprintf(txt, sizeof(txt), "Station %d : %.0f / %d kg (%.0f %%) - %s", n, city_kg[n],
                 CITY_BIN_CAPACITY, 100.0 * city_kg[n] / CITY_BIN_CAPACITY, gw);
    }
    gtk_label_set_text(GTK_LABEL(lbl_info), txt);
}

static void refresh_gateways(void)
{ /* compteur d'economie + etat des pannes */
    int down = 0, nosig = 0;
    char txt[300];
    for (int n = 1; n < NB_NODES; n++)
    {
        if (gw_failed[n])
            down++;
        if (!station_has_signal(n))
            nosig++;
    }
    snprintf(txt, sizeof(txt), "%d passerelles suffisent pour couvrir %d stations (%d evitees).",
             gw_min, NB_NODES - 1, NB_NODES - 1 - gw_min);
    if (down)
    {
        char more[120];
        snprintf(more, sizeof(more), "  Panne : %d passerelle(s), %d station(s) sans signal.", down, nosig);
        g_strlcat(txt, more, sizeof(txt));
    }
    gtk_label_set_text(GTK_LABEL(lbl_gw), txt);
}

static void gw_fail(GtkWidget *w, gpointer d)
{ /* la passerelle de la station choisie tombe en panne */
    (void)w;
    (void)d;
    if (sel_node < 1 || !has_Gateaway(station_by_id[sel_node]))
    {
        gtk_label_set_text(GTK_LABEL(lbl_info), "Cliquez d'abord sur une station avec passerelle (anneau noir).");
        return;
    }
    station_by_id[sel_node]->hasGateway = 0;
    gw_failed[sel_node] = 1;
    int lost = 0;
    for (int n = 1; n < NB_NODES; n++)
        if (!station_has_signal(n))
            lost++;
    log_event("Panne : passerelle de la station %d. %d station(s) sans signal.", sel_node, lost);
    show_station_info(sel_node);
    refresh_gateways();
    gtk_widget_queue_draw(area);
}

static void gw_recalc(GtkWidget *w, gpointer d)
{ /* le back recalcule le placement minimal */
    (void)w;
    (void)d;
    gw_min = min_Gateway(net);
    memset(gw_failed, 0, sizeof(gw_failed));
    log_event("Passerelles recalculees : %d suffisent pour couvrir les %d stations.", gw_min, NB_NODES - 1);
    if (sel_node >= 1)
        show_station_info(sel_node);
    refresh_gateways();
    gtk_widget_queue_draw(area);
}

/* ---------- carte des stations (Cairo) ---------- */
static void to_px(point p, int w, int h, double *x, double *y)
{
    *x = 30 + p.x * (w - 60);
    *y = 28 + p.y * (h - 70);
}

static void centered_text(cairo_t *cr, const char *t, double x, double y)
{
    cairo_text_extents_t e;
    cairo_text_extents(cr, t, &e);
    cairo_move_to(cr, x - e.width / 2 - e.x_bearing, y - e.height / 2 - e.y_bearing);
    cairo_show_text(cr, t);
}

static void edges(cairo_t *cr, station *s, int p, int w, int h)
{
    if (!s)
        return;
    double x1, y1, x2, y2;
    to_px(node_pos[p], w, h, &x1, &y1);
    to_px(node_pos[s->id], w, h, &x2, &y2);
    int dark = has_Gateaway(s) || (p > 0 && has_Gateaway(station_by_id[p]));
    double g = dark ? (dark_mode ? 0.85 : 0.25) : (dark_mode ? 0.35 : 0.75);
    cairo_set_source_rgb(cr, g, g, g);
    cairo_set_line_width(cr, dark ? 3 : 1.5);
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
    cairo_stroke(cr);
    edges(cr, s->left, s->id, w, h);
    edges(cr, s->right, s->id, w, h);
}

static void level_color(int n, double *r, double *g, double *b)
{ /* vert / orange / rouge */
    double f = city_kg[n] / CITY_BIN_CAPACITY;
    if (f >= PICKUP_THRESHOLD)
    {
        *r = 0.86;
        *g = 0.15;
        *b = 0.15;
    }
    else if (f >= 0.6)
    {
        *r = 0.96;
        *g = 0.62;
        *b = 0.04;
    }
    else
    {
        *r = 0.18;
        *g = 0.62;
        *b = 0.35;
    }
}

static gboolean on_draw(GtkWidget *wd, cairo_t *cr, gpointer d)
{
    (void)d;
    int w = gtk_widget_get_allocated_width(wd), h = gtk_widget_get_allocated_height(wd);
    double x, y, r, g, b;

    if (dark_mode)
        cairo_set_source_rgb(cr, 0.09, 0.13, 0.18);
    else
        cairo_set_source_rgb(cr, 0.97, 0.98, 0.99);
    cairo_paint(cr);
    cairo_set_font_size(cr, 12);
    edges(cr, net, 0, w, h);

    if (cur_route.n > 1)
    { /* trajet du camion */
        cairo_set_source_rgb(cr, 0.12, 0.35, 0.80);
        cairo_set_line_width(cr, 4);
        for (int i = 0; i < cur_route.n; i++)
        {
            to_px(node_pos[cur_route.nodes[i]], w, h, &x, &y);
            if (i)
                cairo_line_to(cr, x, y);
            else
                cairo_move_to(cr, x, y);
        }
        cairo_stroke(cr);
    }

    for (int n = 0; n < NB_NODES; n++)
    {
        to_px(node_pos[n], w, h, &x, &y);
        if (n > 0 && city_kg[n] >= PICKUP_THRESHOLD * CITY_BIN_CAPACITY)
        { /* halo pulsant : poubelle pleine */
            double k = 0.5 + 0.5 * sin(pulse);
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 18 + 7 * k, 0, 2 * G_PI);
            cairo_set_source_rgba(cr, 0.86, 0.15, 0.15, 0.12 + 0.28 * (1 - k));
            cairo_fill(cr);
        }
        if (n > 0 && has_Gateaway(station_by_id[n]))
        { /* anneau = passerelle */
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 21, 0, 2 * G_PI);
            cairo_set_source_rgb(cr, dark_mode ? 0.92 : 0.1, dark_mode ? 0.92 : 0.1, dark_mode ? 0.92 : 0.1);
            cairo_set_line_width(cr, 2);
            cairo_stroke(cr);
        }
        if (n > 0 && gw_failed[n])
        { /* passerelle en panne : anneau rouge pointille */
            double dash[2] = {4, 4};
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 21, 0, 2 * G_PI);
            cairo_set_source_rgb(cr, 0.86, 0.15, 0.15);
            cairo_set_line_width(cr, 2);
            cairo_set_dash(cr, dash, 2, 0);
            cairo_stroke(cr);
            cairo_set_dash(cr, NULL, 0, 0);
        }
        if (n == hover_node && n != sel_node)
        { /* survol de la souris */
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 24, 0, 2 * G_PI);
            cairo_set_source_rgba(cr, 0.12, 0.35, 0.80, 0.45);
            cairo_set_line_width(cr, 2);
            cairo_stroke(cr);
        }
        if (n == sel_node)
        { /* station selectionnee */
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 25, 0, 2 * G_PI);
            cairo_set_source_rgb(cr, 0.12, 0.35, 0.80);
            cairo_set_line_width(cr, 2);
            cairo_stroke(cr);
        }
        if (n == 0)
        {
            r = 0.12;
            g = 0.35;
            b = 0.80;
        }
        else if (!station_has_signal(n))
        {
            r = 0.60;
            g = 0.62;
            b = 0.65;
        } /* sans signal : gris */
        else
            level_color(n, &r, &g, &b);
        cairo_new_path(cr);
        cairo_arc(cr, x, y, 15, 0, 2 * G_PI);
        cairo_set_source_rgb(cr, r, g, b);
        cairo_fill(cr);
        if (n > 0)
        { /* anneau de remplissage autour de la station */
            double f = city_kg[n] / CITY_BIN_CAPACITY;
            if (f > 1)
                f = 1;
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 18, 0, 2 * G_PI);
            cairo_set_source_rgba(cr, 0.5, 0.5, 0.5, 0.25);
            cairo_set_line_width(cr, 3);
            cairo_stroke(cr);
            if (f > 0)
            {
                cairo_new_path(cr);
                cairo_arc(cr, x, y, 18, -G_PI / 2, -G_PI / 2 + 2 * G_PI * f);
                cairo_set_source_rgb(cr, r, g, b);
                cairo_set_line_width(cr, 3);
                cairo_stroke(cr);
            }
        }
        char lab[8];
        snprintf(lab, sizeof(lab), n ? "%d" : "D", n);
        cairo_set_source_rgb(cr, 1, 1, 1);
        centered_text(cr, lab, x, y);
    }

    to_px((point){truck_x, truck_y}, w, h, &x, &y); /* camion */
    cairo_set_source_rgb(cr, 0.12, 0.35, 0.80);
    cairo_rectangle(cr, x - 12, y - 30, 24, 13);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1, 1, 1);
    centered_text(cr, "T", x, y - 23);
    return FALSE;
}

static gboolean pulse_tick(gpointer d)
{ /* anime le halo des stations pleines */
    (void)d;
    pulse += 0.14;
    if (area)
        gtk_widget_queue_draw(area);
    return G_SOURCE_CONTINUE;
}

static gboolean on_motion(GtkWidget *wd, GdkEventMotion *ev, gpointer d)
{ /* survol d'une station */
    (void)d;
    int w = gtk_widget_get_allocated_width(wd), h = gtk_widget_get_allocated_height(wd), hit = -1;
    for (int n = 0; n < NB_NODES && hit < 0; n++)
    {
        double x, y;
        to_px(node_pos[n], w, h, &x, &y);
        if (hypot(ev->x - x, ev->y - y) <= 18)
            hit = n;
    }
    if (hit != hover_node)
    {
        hover_node = hit;
        if (hit < 0)
        {
            gtk_widget_set_tooltip_text(wd, NULL);
        }
        else
        {
            char tip[120];
            if (hit == 0)
                snprintf(tip, sizeof(tip), "Depot du camion");
            else
                snprintf(tip, sizeof(tip), "Station %d : %.0f %% rempli", hit, 100.0 * city_kg[hit] / CITY_BIN_CAPACITY);
            gtk_widget_set_tooltip_text(wd, tip);
        }
        gtk_widget_queue_draw(wd);
    }
    return FALSE;
}

static gboolean on_click(GtkWidget *wd, GdkEventButton *ev, gpointer d)
{
    (void)d;
    int w = gtk_widget_get_allocated_width(wd), h = gtk_widget_get_allocated_height(wd);
    for (int n = 0; n < NB_NODES; n++)
    {
        double x, y;
        to_px(node_pos[n], w, h, &x, &y);
        if (hypot(ev->x - x, ev->y - y) <= 18)
        {
            sel_node = n;
            show_station_info(n);
            gtk_widget_queue_draw(wd);
            return TRUE;
        }
    }
    return FALSE;
}

/* ---------- camion et traitement des depots ---------- */
static void recycle_full_bins(void)
{ /* recycle les bacs a 90 % ou plus */
    for (int i = 0; i < NB_BINS; i++)
        if (bins[i].current_kg >= 0.9 * bins[i].capacity_kg)
            log_event("Bac %s a %.0f %% : recyclage (%.0f kg).", bins[i].name,
                      100.0 * bins[i].current_kg / bins[i].capacity_kg, bins[i].current_kg);
    process_bins();
}

static void sort_deposits(void)
{ /* les dechets sont au centre : on les trie */
    if (!deposits_loaded)
    { /* le fichier de depart n'est lu qu'une fois */
        deposits_loaded = 1;
        int n = load_deposits(&queue, "deposits.txt");
        for (waste_element *e = queue.first; e; e = e->next)
            register_client(e->e.client_id);
        process_queue(&queue);
        log_event("%d depot(s) du fichier traites au centre.", n);
    }
    recycle_full_bins(); /* temps de traitement : on recycle les bacs pleins */
    refresh_bins();
    refresh_admin();
    refresh(); /* met a jour les stats du client connecte */
}

static gboolean truck_tick(gpointer d)
{
    (void)d;
    int a = cur_route.nodes[anim_seg], b = cur_route.nodes[anim_seg + 1];
    double dx = node_pos[b].x - node_pos[a].x, dy = node_pos[b].y - node_pos[a].y;
    anim_t += 0.010 / hypot(dx, dy);
    if (anim_t < 1)
    {
        truck_x = node_pos[a].x + dx * anim_t;
        truck_y = node_pos[a].y + dy * anim_t;
    }
    else
    {
        anim_t = 0;
        anim_seg++;
        truck_x = node_pos[b].x;
        truck_y = node_pos[b].y;
        if (b && station_needs_pickup(b))
        {
            double kg = city_kg[b];
            collect_at(b);
            truck_kg += kg;
            log_event("Camion : station %d videe (%.0f kg).", b, kg);
        }
        if (anim_seg >= cur_route.n - 1)
        {
            cur_route.n = 0;
            timer_id = 0;
            gtk_label_set_text(GTK_LABEL(lbl_info), "Le camion est revenu au depot.");
            log_event("Camion revenu au depot avec %.0f kg.", truck_kg);
            set_status("Camion : au depot");
            gtk_widget_queue_draw(area);
            sort_deposits();
            return G_SOURCE_REMOVE;
        }
    }
    gtk_widget_queue_draw(area);
    return G_SOURCE_CONTINUE;
}

static void start_truck(void)
{
    if (timer_id)
        return; /* deja en route */
    anim_seg = 0;
    anim_t = 0;
    truck_kg = 0;
    truck_x = node_pos[0].x;
    truck_y = node_pos[0].y;
    if (plan_route(net, &cur_route))
    {
        timer_id = g_timeout_add(30, truck_tick, NULL);
        gtk_label_set_text(GTK_LABEL(lbl_info), "Le camion est en route...");
        set_status("Camion : en route");
        log_event("Camion parti : %d station(s) a vider, trajet de %.1f km.", cur_route.nb_stops, cur_route.km);
    }
    else
    {
        cur_route.n = 0;
        gtk_label_set_text(GTK_LABEL(lbl_info), "Aucune poubelle n'a depasse 90 %, pas de tournee.");
    }
    gtk_widget_queue_draw(area);
}

static void on_truck(GtkWidget *w, gpointer d)
{
    (void)w;
    (void)d;
    start_truck();
}

/* ---------- simulateur de capteurs ---------- */
static int any_full(void)
{
    for (int n = 1; n < NB_NODES; n++)
        if (station_needs_pickup(n))
            return 1;
    return 0;
}

static void station_filled(int n, double before)
{ /* alerte + depart auto du camion */
    double thr = PICKUP_THRESHOLD * CITY_BIN_CAPACITY;
    if (before < thr && city_kg[n] >= thr)
        log_event("Alerte capteur : station %d depasse 90 %% (%.0f kg).", n, city_kg[n]);
    if (!timer_id && any_full())
        start_truck();
    gtk_widget_queue_draw(area);
}

static gboolean sim_tick(gpointer d)
{ /* une poubelle de la ville se remplit un peu */
    (void)d;
    int n = 1 + rand() % (NB_NODES - 1);
    double before = city_kg[n];
    city_kg[n] += 30 + rand() % 61;
    if (city_kg[n] > CITY_BIN_CAPACITY)
        city_kg[n] = CITY_BIN_CAPACITY;
    station_filled(n, before);
    return G_SOURCE_CONTINUE;
}

static void on_sim_toggle(GtkWidget *w, gpointer d)
{
    (void)d;
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w)))
    {
        if (!sim_id)
            sim_id = g_timeout_add(1500, sim_tick, NULL);
        gtk_button_set_label(GTK_BUTTON(w), "Simulation des capteurs : ON");
        log_event("Simulation des capteurs activee.");
    }
    else
    {
        if (sim_id)
            g_source_remove(sim_id);
        sim_id = 0;
        gtk_button_set_label(GTK_BUTTON(w), "Simulation des capteurs : OFF");
        log_event("Simulation des capteurs arretee.");
    }
}

static void fill_station(GtkWidget *w, gpointer d)
{ /* +100 kg sur la station choisie */
    (void)w;
    (void)d;
    if (sel_node < 1)
    {
        gtk_label_set_text(GTK_LABEL(lbl_info), "Cliquez d'abord sur une station de la carte.");
        return;
    }
    double before = city_kg[sel_node];
    city_kg[sel_node] += 100;
    if (city_kg[sel_node] > CITY_BIN_CAPACITY)
        city_kg[sel_node] = CITY_BIN_CAPACITY;
    log_event("Station %d remplie : %.0f / %d kg.", sel_node, city_kg[sel_node], CITY_BIN_CAPACITY);
    station_filled(sel_node, before);
}

/* ---------- formulaire : nouveau depot ---------- */
static int next_deposit_id(void)
{ /* un id jamais utilise */
    int m = 1000;
    for (int i = 0; i < nb_clients; i++)
        for (int j = 0; j < clients[i].nb_trash; j++)
            if (clients[i].Trash[j].id >= m)
                m = clients[i].Trash[j].id + 1;
    for (suspect *s = sus_log; s; s = s->next)
        if (s->d.id >= m)
            m = s->d.id + 1;
    for (int i = 0; i < NB_BINS; i++)
        for (bin_element *e = bins[i].first; e; e = e->next)
            if (e->id >= m)
                m = e->id + 1;
    return m;
}

static void add_deposit(GtkWidget *w, gpointer d)
{
    (void)w;
    (void)d;
    char kgtxt[40], msg[300];
    snprintf(kgtxt, sizeof(kgtxt), "%s", gtk_entry_get_text(GTK_ENTRY(dep_weight)));
    for (char *p = kgtxt; *p; p++)
        if (*p == ',')
            *p = '.';
    int cid = atoi(gtk_entry_get_text(GTK_ENTRY(dep_client)));
    double kg = atof(kgtxt);
    char *type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(dep_type));

    if (cid <= 0)
        snprintf(msg, sizeof(msg), "Id client invalide.");
    else if (kg <= 0)
        snprintf(msg, sizeof(msg), "Poids invalide.");
    else if (!type || !*type)
        snprintf(msg, sizeof(msg), "Choisissez un type de dechet.");
    else
    {
        int known = find_client(cid) >= 0;
        int idx = register_client(cid);
        if (idx < 0)
            snprintf(msg, sizeof(msg), "Impossible de creer le client %d.", cid);
        else
        {
            Deposit dep;
            memset(&dep, 0, sizeof(dep));
            dep.id = next_deposit_id();
            snprintf(dep.type, sizeof(dep.type), "%s", type);
            dep.weight_kg = kg;
            dep.client_id = cid;
            time_t t = time(NULL);
            strftime(dep.date, sizeof(dep.date), "%Y-%m-%d", localtime(&t));
            if (!known)
                log_event("Nouveau client #%d.", cid);

            Client *c = &clients[idx];
            int n0 = c->nb_trash;
            double p0 = c->points;
            suspect *s0 = sus_log;
            judge_deposit(dep); /* le back fait tout : tri, bac, points */

            if (c->nb_trash > n0 || c->points > p0)
            {
                const char *cat = c->nb_trash > n0 ? c->Trash[c->nb_trash - 1].type : dep.type;
                snprintf(msg, sizeof(msg), "Depot #%d : %s %.1f kg accepte (client %d), +%.0f pts.",
                         dep.id, cat, kg, cid, c->points - p0);
                bin *b = find_bin(cat);
                if (b && b->current_kg >= 0.9 * b->capacity_kg)
                    log_event("Alerte : bac %s a %.0f %%.", b->name, 100.0 * b->current_kg / b->capacity_kg);
            }
            else if (sus_log != s0)
            {
                snprintf(msg, sizeof(msg), "Depot #%d mis en attente : %s.", dep.id, sus_log->reason);
            }
            else
            {
                snprintf(msg, sizeof(msg), "Depot #%d rejete (bac plein, historique plein ou invalide).", dep.id);
            }
            log_event("%s", msg);
            recycle_full_bins();
            gtk_entry_set_text(GTK_ENTRY(dep_weight), "");
            refresh_bins();
            refresh_admin();
            refresh();
        }
    }
    gtk_label_set_text(GTK_LABEL(dep_msg), msg);
    g_free(type);
}

/* ---------- question oui/non de l'arbre de decision (ask_hook du back) ---------- */
static int gui_ask(const char *q, const char *item)
{
    int r = lookup_answer(q, item); /* si la reponse est dans answers.txt, pas de fenetre */
    if (r != -1)
        return r;
    GtkWidget *dlg = gtk_message_dialog_new(GTK_WINDOW(win), GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION,
                                            GTK_BUTTONS_YES_NO, "%s", item);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg), "%s", q);
    int resp = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    return resp == GTK_RESPONSE_YES;
}

static void on_quit(GtkWidget *w, gpointer d)
{
    (void)w;
    (void)d;
    if (timer_id)
        g_source_remove(timer_id);
    if (sim_id)
        g_source_remove(sim_id);
    if (pulse_id)
        g_source_remove(pulse_id);
    save_clients("clients.dat");
    save_bins("bins.txt");
    save_suspects("suspects.txt");
    gtk_main_quit();
}

/* ---------- construction de la fenetre ---------- */
int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);
    srand((unsigned)time(NULL));
    init_bins();
    init_waste(&queue);
    net = build_station_tree();
    gw_min = min_Gateway(net);
    load_clients("clients.dat");
    load_bins("bins.txt");
    load_suspects("suspects.txt");
    read_sensors("sensors.txt");
    load_css();

    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Centre de recyclage intelligent");
    gtk_window_set_default_size(GTK_WINDOW(win), 1280, 760);
    g_signal_connect(win, "destroy", G_CALLBACK(on_quit), NULL);
    ask_hook = gui_ask;

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(root), 12);
    GtkWidget *outer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(win), outer);
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    add_class(header, "header");
    GtkWidget *htxt = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    label(htxt, "Centre de recyclage intelligent", "h-title");
    label(htxt, "Tri des dechets, points, CO2 et tournees du camion en direct", "h-sub");
    gtk_box_pack_start(GTK_BOX(header), htxt, FALSE, FALSE, 0);
    GtkWidget *dk = gtk_toggle_button_new_with_label("Mode sombre");
    add_class(dk, "ghost");
    g_signal_connect(dk, "toggled", G_CALLBACK(on_dark_toggle), NULL);
    gtk_box_pack_end(GTK_BOX(header), dk, FALSE, FALSE, 0);
    lbl_status = gtk_label_new("Camion : au depot");
    add_class(lbl_status, "pill");
    gtk_box_pack_end(GTK_BOX(header), lbl_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(outer), header, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(outer), root, TRUE, TRUE, 0);

    /* ----- colonne gauche : pages login / client / admin ----- */
    stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(sw, 370, -1);
    gtk_container_add(GTK_CONTAINER(sw), stack);
    gtk_box_pack_start(GTK_BOX(root), sw, FALSE, FALSE, 0);

    GtkWidget *login = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_valign(login, GTK_ALIGN_CENTER);
    gtk_container_set_border_width(GTK_CONTAINER(login), 8);
    label(login, "Centre de recyclage", "title");
    label(login, "Connectez-vous avec votre id client.", "caption");
    id_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(id_entry), "id client (ex. 1)");
    g_signal_connect(id_entry, "activate", G_CALLBACK(do_login), GINT_TO_POINTER(0));
    gtk_box_pack_start(GTK_BOX(login), id_entry, FALSE, FALSE, 0);
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    button(row, "Connexion", "primary", G_CALLBACK(do_login), GINT_TO_POINTER(0));
    button(row, "Inscription", NULL, G_CALLBACK(do_login), GINT_TO_POINTER(1));
    gtk_box_pack_start(GTK_BOX(login), row, FALSE, FALSE, 0);
    login_msg = label(login, "", "caption");
    gtk_box_pack_start(GTK_BOX(login), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 6);
    button(login, "Espace admin", NULL, G_CALLBACK(go_admin), NULL);
    gtk_stack_add_named(GTK_STACK(stack), login, "login");

    GtkWidget *client = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(client), 4);
    lbl_name = label(client, "", "title2");
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
    gtk_grid_attach(GTK_GRID(grid), metric_card("Points", &val_points, "m-points"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), metric_card("CO2 economise", &val_co2, "m-co2"), 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), metric_card("Classement", &val_rank, "m-rank"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), metric_card("Arbres equivalents", &val_trees, "m-trees"), 1, 1, 1, 1);
    gtk_box_pack_start(GTK_BOX(client), grid, FALSE, FALSE, 0);
    text_card(client, "Classement (top 5)", &lbl_board);
    text_card(client, "Alertes", &lbl_warn);
    text_card(client, "Derniers depots", &lbl_recent);
    GtkWidget *out = gtk_button_new_with_label("Deconnexion");
    g_signal_connect(out, "clicked", G_CALLBACK(do_logout), NULL);
    gtk_box_pack_start(GTK_BOX(client), out, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(stack), client, "client");

    GtkWidget *admin = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(admin), 4);
    label(admin, "Espace admin", "title2");
    text_card(admin, "Depots en attente de validation", &lbl_admin);
    admin_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(admin_entry), "id du depot");
    gtk_box_pack_start(GTK_BOX(admin), admin_entry, FALSE, FALSE, 0);
    GtkWidget *arow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    button(arow, "Approuver", "primary", G_CALLBACK(admin_action), GINT_TO_POINTER(1));
    button(arow, "Rejeter", "danger", G_CALLBACK(admin_action), GINT_TO_POINTER(0));
    gtk_box_pack_start(GTK_BOX(admin), arow, FALSE, FALSE, 0);
    admin_msg = label(admin, "", "caption");
    GtkWidget *back = gtk_button_new_with_label("Retour");
    g_signal_connect(back, "clicked", G_CALLBACK(do_logout), NULL);
    gtk_box_pack_start(GTK_BOX(admin), back, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(stack), admin, "admin");

    /* ----- colonne centrale : carte + bacs ----- */
    GtkWidget *mid = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_box_pack_start(GTK_BOX(root), mid, TRUE, TRUE, 0);

    GtkWidget *map_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_class(map_card, "card");
    label(map_card, "Reseau de stations", "title2");
    area = gtk_drawing_area_new();
    gtk_widget_set_size_request(area, 460, 300);
    gtk_widget_add_events(area, GDK_BUTTON_PRESS_MASK | GDK_POINTER_MOTION_MASK);
    g_signal_connect(area, "draw", G_CALLBACK(on_draw), NULL);
    g_signal_connect(area, "button-press-event", G_CALLBACK(on_click), NULL);
    g_signal_connect(area, "motion-notify-event", G_CALLBACK(on_motion), NULL);
    gtk_box_pack_start(GTK_BOX(map_card), area, TRUE, TRUE, 0);
    lbl_info = label(map_card, "Cliquez sur une station pour voir son remplissage.", NULL);
    label(map_card, "Vert : moins de 60 %   Orange : 60 % et plus   Rouge : 90 % et plus   "
                    "Anneau noir : passerelle   Gris : sans signal   Anneau rouge pointille : en panne   Anneau colore autour d'une station : remplissage",
          "caption");
    GtkWidget *trow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    button(trow, "Envoyer le camion", "primary", G_CALLBACK(on_truck), NULL);
    button(trow, "Remplir la station (+100 kg)", NULL, G_CALLBACK(fill_station), NULL);
    gtk_box_pack_start(GTK_BOX(map_card), trow, FALSE, FALSE, 0);
    GtkWidget *grow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    button(grow, "Panne de passerelle", "danger", G_CALLBACK(gw_fail), NULL);
    button(grow, "Recalculer les passerelles", NULL, G_CALLBACK(gw_recalc), NULL);
    gtk_box_pack_start(GTK_BOX(map_card), grow, FALSE, FALSE, 0);
    lbl_gw = label(map_card, "", "caption");
    GtkWidget *sim = gtk_toggle_button_new_with_label("Simulation des capteurs : ON");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(sim), TRUE);
    g_signal_connect(sim, "toggled", G_CALLBACK(on_sim_toggle), NULL);
    gtk_box_pack_start(GTK_BOX(map_card), sim, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mid), map_card, TRUE, TRUE, 0);

    GtkWidget *bins_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_class(bins_card, "card");
    label(bins_card, "Bacs du centre", "title2");
    GtkWidget *bgrid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(bgrid), 6);
    gtk_grid_set_column_spacing(GTK_GRID(bgrid), 12);
    gtk_grid_set_column_homogeneous(GTK_GRID(bgrid), TRUE);
    for (int i = 0; i < NB_BINS; i++)
    {
        bin_bar[i] = gtk_progress_bar_new();
        gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(bin_bar[i]), TRUE);
        gtk_grid_attach(GTK_GRID(bgrid), bin_bar[i], i % 2, i / 2, 1, 1);
    }
    gtk_box_pack_start(GTK_BOX(bins_card), bgrid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mid), bins_card, FALSE, FALSE, 0);

    /* ----- colonne droite : formulaire de depot + journal ----- */
    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_size_request(right, 290, -1);
    gtk_box_pack_start(GTK_BOX(root), right, FALSE, FALSE, 0);

    GtkWidget *form = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_class(form, "card");
    label(form, "Nouveau depot", "title2");
    label(form, "Client (id)", "caption");
    dep_client = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(dep_client), "1");
    gtk_box_pack_start(GTK_BOX(form), dep_client, FALSE, FALSE, 0);
    label(form, "Type de dechet (liste, ou tapez un objet)", "caption");
    dep_type = gtk_combo_box_text_new_with_entry();
    for (int i = 0; i < NB_BINS; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(dep_type), bins[i].name);
    gtk_combo_box_set_active(GTK_COMBO_BOX(dep_type), 0);
    gtk_box_pack_start(GTK_BOX(form), dep_type, FALSE, FALSE, 0);
    label(form, "Poids (kg)", "caption");
    dep_weight = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(dep_weight), "ex. 12.5");
    g_signal_connect(dep_weight, "activate", G_CALLBACK(add_deposit), NULL);
    gtk_box_pack_start(GTK_BOX(form), dep_weight, FALSE, FALSE, 0);
    button(form, "Ajouter le depot", "primary", G_CALLBACK(add_deposit), NULL);
    dep_msg = label(form, "", "caption");
    gtk_box_pack_start(GTK_BOX(right), form, FALSE, FALSE, 0);

    GtkWidget *jcard = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_class(jcard, "card");
    label(jcard, "Journal en direct", "title2");
    log_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(log_view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(log_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(log_view), GTK_WRAP_WORD_CHAR);
    GtkWidget *lsw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(lsw), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(lsw, -1, 200);
    gtk_container_add(GTK_CONTAINER(lsw), log_view);
    gtk_box_pack_start(GTK_BOX(jcard), lsw, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(right), jcard, TRUE, TRUE, 0);

    gtk_widget_show_all(win);
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "login");
    refresh_bins();
    refresh_admin();
    refresh_gateways();
    log_event("Centre demarre : 11 stations surveillees, %d passerelle(s) minimum.", gw_min);

    truck_x = node_pos[0].x;
    truck_y = node_pos[0].y;
    start_truck();                                  /* comme avant : la tournee demarre toute seule */
    sim_id = g_timeout_add(1500, sim_tick, NULL);   /* simulateur de capteurs (bouton ON/OFF) */
    pulse_id = g_timeout_add(60, pulse_tick, NULL); /* animation des alertes */

    gtk_main();
    return 0;
}
