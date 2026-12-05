#include <stdio.h>
#include <math.h>
#include <gtk/gtk.h>
#include "waste.c"
#include "network.c"

static GtkWidget *area, *stack, *id_entry, *login_msg, *lbl_stats, *lbl_board, *lbl_warn;
static station *net;
static waste queue;
static int me = -1;
static route cur_route;
static int anim_seg = 0;
static double anim_t = 0, truck_x, truck_y;
static guint timer_id = 0;

static int by_points(const void *a, const void *b) {
    double pa = clients[*(const int *)a].points, pb = clients[*(const int *)b].points;
    return (pb > pa) - (pb < pa);
}

static void refresh(void) {
    Client *c = &clients[me];
    double co2 = client_co2(c);
    int order[MAX_CLIENTS], rank = 0;
    char txt[256], board[512] = "", warn[1024] = "", line[160];

    for (int i = 0; i < nb_clients; i++) order[i] = i;
    qsort(order, nb_clients, sizeof(int), by_points);
    for (int i = 0; i < nb_clients; i++) {
        if (order[i] == me) rank = i + 1;
        if (i >= 5) continue;
        snprintf(line, sizeof(line), "%d. %s  %.1f pts%s\n", i + 1, clients[order[i]].name,
                 clients[order[i]].points, order[i] == me ? "  <- you" : "");
        g_strlcat(board, line, sizeof(board));
    }
    snprintf(txt, sizeof(txt), "%s (id %d)\nPoints: %.1f\nCO2 saved: %.1f kg = %.1f tree-years\nRank: %d / %d",
             c->name, c->id, c->points, co2, co2 / TREE_KG_CO2, rank, nb_clients);
    gtk_label_set_text(GTK_LABEL(lbl_stats), txt);
    gtk_label_set_text(GTK_LABEL(lbl_board), board);

    for (suspect *s = sus_log; s; s = s->next)
        if (s->d.client_id == c->id) {
            snprintf(line, sizeof(line), "Deposit #%d (%s, %.1f kg) on hold: %s\n",
                     s->d.id, s->d.type, s->d.weight_kg, s->reason);
            g_strlcat(warn, line, sizeof(warn));
        }
    if (c->nb_trash >= MAX_DEPOSITS) g_strlcat(warn, "Your deposit history is full.\n", sizeof(warn));
    gtk_label_set_text(GTK_LABEL(lbl_warn), *warn ? warn : "No warnings.");
}

static void do_login(GtkWidget *w, gpointer reg) {
    (void)w;
    int id = atoi(gtk_entry_get_text(GTK_ENTRY(id_entry)));
    int idx = id <= 0 ? -1 : (GPOINTER_TO_INT(reg) ? register_client(id) : find_client(id));
    if (idx < 0) {
        gtk_label_set_text(GTK_LABEL(login_msg), GPOINTER_TO_INT(reg) ? "Cannot register this id." : "Unknown id, register first.");
        return;
    }
    me = idx;
    gtk_label_set_text(GTK_LABEL(login_msg), "");
    refresh();
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "client");
}

static void do_logout(GtkWidget *w, gpointer d) {
    (void)w; (void)d;
    me = -1;
    gtk_entry_set_text(GTK_ENTRY(id_entry), "");
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "login");
}

static void to_px(point p, int w, int h, double *x, double *y) {
    *x = 30 + p.x * (w - 60);
    *y = 28 + p.y * (h - 100);
}

static void centered_text(cairo_t *cr, const char *t, double x, double y) {
    cairo_text_extents_t e;
    cairo_text_extents(cr, t, &e);
    cairo_move_to(cr, x - e.width / 2 - e.x_bearing, y - e.height / 2 - e.y_bearing);
    cairo_show_text(cr, t);
}

static void edges(cairo_t *cr, station *s, int p, int w, int h) {
    if (!s) return;
    double x1, y1, x2, y2;
    to_px(node_pos[p], w, h, &x1, &y1);
    to_px(node_pos[s->id], w, h, &x2, &y2);
    int dark = has_Gateaway(s) || (p > 0 && has_Gateaway(station_by_id[p]));
    double g = dark ? 0.2 : 0.72;
    cairo_set_source_rgb(cr, g, g, g);
    cairo_set_line_width(cr, dark ? 2.5 : 1.5);
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
    cairo_stroke(cr);
    edges(cr, s->left, s->id, w, h);
    edges(cr, s->right, s->id, w, h);
}

static gboolean on_draw(GtkWidget *wd, cairo_t *cr, gpointer d) {
    (void)d;
    int w = gtk_widget_get_allocated_width(wd), h = gtk_widget_get_allocated_height(wd);
    double x, y;

    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_paint(cr);
    cairo_set_font_size(cr, 12);
    edges(cr, net, 0, w, h);

    if (cur_route.n > 1) {
        cairo_set_source_rgb(cr, 0.1, 0.35, 0.8);
        cairo_set_line_width(cr, 4);
        for (int i = 0; i < cur_route.n; i++) {
            to_px(node_pos[cur_route.nodes[i]], w, h, &x, &y);
            if (i) cairo_line_to(cr, x, y); else cairo_move_to(cr, x, y);
        }
        cairo_stroke(cr);
    }

    for (int n = 0; n < NB_NODES; n++) {
        to_px(node_pos[n], w, h, &x, &y);
        int full = n > 0 && station_needs_pickup(n);
        if (n > 0 && has_Gateaway(station_by_id[n])) {
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 21, 0, 2 * G_PI);
            cairo_set_source_rgb(cr, 0, 0, 0);
            cairo_set_line_width(cr, 1.5);
            cairo_stroke(cr);
        }
        cairo_new_path(cr);
        cairo_arc(cr, x, y, 15, 0, 2 * G_PI);
        cairo_set_source_rgb(cr, !full, !full, !full);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0, 0, 0);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);
        char lab[8];
        snprintf(lab, sizeof(lab), n ? "%d" : "D", n);
        cairo_set_source_rgb(cr, full, full, full);
        centered_text(cr, lab, x, y);
    }

    to_px((point){truck_x, truck_y}, w, h, &x, &y);
    cairo_set_source_rgb(cr, 0.1, 0.35, 0.8);
    cairo_rectangle(cr, x - 11, y - 28, 22, 12);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1, 1, 1);
    centered_text(cr, "T", x, y - 22);
    return FALSE;
}

static void sort_deposits(void) {              /* the trash is at the center: sort it */
    load_deposits(&queue, "deposits.txt");
    for (waste_element *e = queue.first; e; e = e->next) register_client(e->e.client_id);
    process_queue(&queue);
    process_bins();                            /* processing time: recycle the full bins */
    if (me >= 0) refresh();                    /* update the stats if a client is logged in */
}

static gboolean truck_tick(gpointer d) {
    (void)d;
    int a = cur_route.nodes[anim_seg], b = cur_route.nodes[anim_seg + 1];
    double dx = node_pos[b].x - node_pos[a].x, dy = node_pos[b].y - node_pos[a].y;
    anim_t += 0.010 / hypot(dx, dy);
    if (anim_t < 1) {
        truck_x = node_pos[a].x + dx * anim_t;
        truck_y = node_pos[a].y + dy * anim_t;
    } else {
        anim_t = 0;
        anim_seg++;
        truck_x = node_pos[b].x;
        truck_y = node_pos[b].y;
        if (b && station_needs_pickup(b)) collect_at(b);
        if (anim_seg >= cur_route.n - 1) {
            cur_route.n = 0;
            timer_id = 0;
            gtk_widget_queue_draw(area);
            sort_deposits();
            return G_SOURCE_REMOVE;
        }
    }
    gtk_widget_queue_draw(area);
    return G_SOURCE_CONTINUE;
}

static void on_quit(GtkWidget *w, gpointer d) {
    (void)w; (void)d;
    if (timer_id) g_source_remove(timer_id);
    save_clients("clients.dat");
    save_bins("bins.txt");
    save_suspects("suspects.txt");
    gtk_main_quit();
}

static GtkWidget *label(GtkWidget *box, const char *title) {
    GtkWidget *l = gtk_label_new(NULL);
    if (title) {
        char *m = g_markup_printf_escaped("<b>%s</b>", title);
        gtk_label_set_markup(GTK_LABEL(l), m);
        g_free(m);
    }
    gtk_label_set_xalign(GTK_LABEL(l), 0);
    gtk_box_pack_start(GTK_BOX(box), l, FALSE, FALSE, 0);
    return l;
}

static GtkWidget *button(GtkWidget *box, const char *text, GCallback cb, gpointer data) {
    GtkWidget *b = gtk_button_new_with_label(text);
    g_signal_connect(b, "clicked", cb, data);
    gtk_box_pack_start(GTK_BOX(box), b, TRUE, TRUE, 0);
    return b;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    init_bins();
    init_waste(&queue);
    net = build_station_tree();
    min_Gateway(net);
    load_clients("clients.dat");
    load_bins("bins.txt");
    load_suspects("suspects.txt");
    read_sensors("sensors.txt");

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Recycling center");
    gtk_window_set_default_size(GTK_WINDOW(win), 960, 560);
    g_signal_connect(win, "destroy", G_CALLBACK(on_quit), NULL);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(root), 10);
    gtk_container_add(GTK_CONTAINER(win), root);

    stack = gtk_stack_new();
    gtk_widget_set_size_request(stack, 300, -1);
    gtk_box_pack_start(GTK_BOX(root), stack, FALSE, FALSE, 0);

    GtkWidget *login = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_valign(login, GTK_ALIGN_CENTER);
    id_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(id_entry), "client id");
    g_signal_connect(id_entry, "activate", G_CALLBACK(do_login), GINT_TO_POINTER(0));
    gtk_box_pack_start(GTK_BOX(login), id_entry, FALSE, FALSE, 0);
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    button(row, "Login", G_CALLBACK(do_login), GINT_TO_POINTER(0));
    button(row, "Register", G_CALLBACK(do_login), GINT_TO_POINTER(1));
    gtk_box_pack_start(GTK_BOX(login), row, FALSE, FALSE, 0);
    login_msg = label(login, NULL);
    gtk_stack_add_named(GTK_STACK(stack), login, "login");

    GtkWidget *client = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    lbl_stats = label(client, NULL);
    label(client, "Leaderboard");
    lbl_board = label(client, NULL);
    label(client, "Warnings");
    lbl_warn = label(client, NULL);
    GtkWidget *out = gtk_button_new_with_label("Logout");
    g_signal_connect(out, "clicked", G_CALLBACK(do_logout), NULL);
    gtk_box_pack_end(GTK_BOX(client), out, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(stack), client, "client");

    area = gtk_drawing_area_new();
    gtk_widget_set_size_request(area, 520, 360);
    g_signal_connect(area, "draw", G_CALLBACK(on_draw), NULL);
    gtk_box_pack_start(GTK_BOX(root), area, TRUE, TRUE, 0);

    gtk_widget_show_all(win);
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "login");

    truck_x = node_pos[0].x;
    truck_y = node_pos[0].y;
    if (plan_route(net, &cur_route)) timer_id = g_timeout_add(30, truck_tick, NULL);
    else cur_route.n = 0;

    gtk_main();
    return 0;
}
