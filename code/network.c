#include <stdio.h>
#include <stdlib.h>
#include "recycling.h"

/* ================= STATION NETWORK (binary tree) ================= */
station *new_station(int id, station *righty, station *lefty) {   /* note: right first, then left */
    station *s = calloc(1, sizeof(station));
    if (!s) return NULL;
    s->id = id;
    s->right = righty;
    s->left = lefty;
    return s;
}

/* greedy bottom-up: 0 = not covered, 1 = covered, 2 = has a gateway */
static int place(station *s, int *c) {
    if (!s) return 1;
    int l = place(s->left, c);
    int r = place(s->right, c);
    if (!l || !r) {
        s->hasGateway = 1;
        (*c)++;
        return 2;
    }
    return (l == 2 || r == 2);
}

static void clear_gateways(station *s) {
    if (!s) return;
    s->hasGateway = 0;
    clear_gateways(s->left);
    clear_gateways(s->right);
}

int min_Gateway(station *s) {
    int c = 0;
    clear_gateways(s);
    if (place(s, &c) == 0) {
        s->hasGateway = 1;
        c++;
    }
    return c;
}

int has_Gateaway(station *s) {
    return (s != NULL && s->hasGateway == 1);
}

int is_covered(station *s, station *x) {
    if (!s) return 0;
    else if (s->left == x || s->right == x)
        return (has_Gateaway(s) || has_Gateaway(x) || has_Gateaway(x->right) || has_Gateaway(x->left));
    int l = is_covered(s->left, x);
    int r = is_covered(s->right, x);
    return (l || r);
}

/* prints every station with its gateway / covered state */
void show_stations(station *root, station *s) {
    if (!s) return;
    show_stations(root, s->left);
    int cov = (s == root) ? (has_Gateaway(s) || has_Gateaway(s->left) || has_Gateaway(s->right))
                          : is_covered(root, s);
    printf("Station %d: gateway=%d covered=%d\n", s->id, s->hasGateway, cov);
    show_stations(root, s->right);
}

void free_stations(station *s) {
    if (!s) return;
    free_stations(s->left);
    free_stations(s->right);
    free(s);
}

/* example station tree, 4 levels deep:
 *               1
 *         2           3
 *       4   5       6   7
 *      8 9  10     11
 * (new_station takes the RIGHT child first, then the left) */
station *station_by_id[NB_NODES];

static void register_stations(station *s) {
    if (!s) return;
    station_by_id[s->id] = s;
    register_stations(s->left);
    register_stations(s->right);
}

station *build_station_tree(void) {
    station *s8 = new_station(8, NULL, NULL), *s9 = new_station(9, NULL, NULL);
    station *s10 = new_station(10, NULL, NULL), *s11 = new_station(11, NULL, NULL);
    station *s7 = new_station(7, NULL, NULL);
    station *s4 = new_station(4, s9, s8);
    station *s5 = new_station(5, NULL, s10);
    station *s6 = new_station(6, NULL, s11);
    station *s2 = new_station(2, s5, s4);
    station *s3 = new_station(3, s7, s6);
    station *s1 = new_station(1, s3, s2);
    register_stations(s1);
    return s1;
}

/* ================= TRUCK ROUTE ================= */
/* where each node is drawn (0..1), indexed by station id; the depot sits above the root */
const point node_pos[NB_NODES] = {
    {0.591, 0.02},                                                         /* depot */
    {0.591, 0.22},                                                         /* 1 */
    {0.318, 0.44}, {0.864, 0.44},                                          /* 2, 3 */
    {0.136, 0.66}, {0.500, 0.66}, {0.773, 0.66}, {0.955, 0.66},            /* 4, 5, 6, 7 */
    {0.045, 0.88}, {0.227, 0.88}, {0.409, 0.88}, {0.682, 0.88}             /* 8, 9, 10, 11 */
};

/* km of the road from each station up to its parent (the depot for the root) */
static const int km_to_parent[NB_NODES] = {0, 4, 6, 4, 3, 5, 3, 2, 3, 2, 4, 3};

/* which station each bin sits at, same order as init_bins() (placeholder layout) */
static const int bin_station[NB_BINS] = {8, 9, 10, 11, 7, 4, 5, 6, 2, 3, 1, 9, 10, 11};

int station_needs_pickup(int node) {
    for (int i = 0; i < NB_BINS; i++)
        if (bin_station[i] == node && city_kg[i] >= PICKUP_THRESHOLD * bins[i].capacity_kg)
            return 1;
    return 0;
}

/* does this station, or anything below it, need a pickup? */
static int subtree_needs(station *s) {
    if (!s) return 0;
    return station_needs_pickup(s->id) || subtree_needs(s->left) || subtree_needs(s->right);
}

static void add_node(route *r, int id) {
    if (r->n < 64) r->nodes[r->n++] = id;
}

/* the truck is at s: go down into every child subtree that needs a pickup, then come back up */
static void walk(station *s, route *r) {
    station *kids[2] = { s->left, s->right };
    for (int i = 0; i < 2; i++) {
        station *c = kids[i];
        if (!c || !subtree_needs(c)) continue;
        r->km += km_to_parent[c->id];     /* down */
        add_node(r, c->id);
        walk(c, r);
        r->km += km_to_parent[c->id];     /* back up */
        add_node(r, s->id);
    }
}

/* in a tree there is only one road between two stations, so the shortest round trip
 * is: depot -> root, visit only the branches that need a pickup, and come back */
int plan_route(station *root, route *r) {
    r->n = 0;
    r->km = 0;
    r->nb_stops = 0;
    for (int s = 1; s < NB_NODES; s++)
        if (station_needs_pickup(s)) r->nb_stops++;
    if (!r->nb_stops || !subtree_needs(root)) return 0;

    add_node(r, 0);
    r->km += km_to_parent[root->id];      /* depot -> root */
    add_node(r, root->id);
    walk(root, r);
    r->km += km_to_parent[root->id];      /* root -> depot */
    add_node(r, 0);
    return r->nb_stops;
}

/* empty the bins at this station that are over the threshold */
float collect_at(int node) {
    float total = 0;
    for (int i = 0; i < NB_BINS; i++)
        if (bin_station[i] == node && city_kg[i] >= PICKUP_THRESHOLD * bins[i].capacity_kg) {
            total += city_kg[i];
            city_kg[i] = 0;
        }
    printf("%.1f kg of unsorted trash brought to the center\n", total);
    return total;
}

void show_route(FILE *out, const route *r) {
    fprintf(out, "Truck route (%.1f km): ", r->km);
    for (int i = 0; i < r->n; i++) {
        if (r->nodes[i] == 0) fprintf(out, "Depot");
        else fprintf(out, "S%d", r->nodes[i]);
        if (i < r->n - 1) fprintf(out, " -> ");
    }
    fprintf(out, "\n");
}
