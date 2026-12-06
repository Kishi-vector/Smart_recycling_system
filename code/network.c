//most of these functions are inspired by leet-code problems i solved this semester and felt that it's pertinent to add them here as long as it serves a purpose
#include <stdio.h>
#include <stdlib.h>
#include "recycling.h"
//comments here are in english//
//this part handles our network of stations
station *new_station(int id, station *righty, station *lefty) {   //creates a new station
    station *s = calloc(1, sizeof(station));
    if (!s) return NULL;
    s->id = id;
    s->right = righty;
    s->left = lefty;
    return s;
}

// 0 = not covered, 1 = covered, 2 = has a gateway
static int place(station *s, int *c) { //puts the minimum amount of gateways that would track our sensors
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

static void clear_gateways(station *s) { //clears the tree before we place our gateways
    if (!s) return;
    s->hasGateway = 0;
    clear_gateways(s->left);
    clear_gateways(s->right);
}

int min_Gateway(station *s) { //puts the minimum amount of gateways that would track our sensors
    int c = 0;
    clear_gateways(s);
    if (place(s, &c) == 0) {
        s->hasGateway = 1;
        c++;
    }
    return c;
}

int has_Gateaway(station *s) { //checks if a station has a gateway
    return (s != NULL && s->hasGateway == 1);
}

int is_covered(station *s, station *x) { //checks if a station is covered by an existing gateway
    if (!s) return 0;
    else if (s->left == x || s->right == x)
        return (has_Gateaway(s) || has_Gateaway(x) || has_Gateaway(x->right) || has_Gateaway(x->left));
    int l = is_covered(s->left, x);
    int r = is_covered(s->right, x);
    return (l || r);
}

void show_stations(station *root, station *s) { //prints stations and their state
    if (!s) return;
    show_stations(root, s->left);
    int cov = (s == root) ? (has_Gateaway(s) || has_Gateaway(s->left) || has_Gateaway(s->right))
                          : is_covered(root, s);
    printf("Station %d: gateway=%d covered=%d\n", s->id, s->hasGateway, cov);
    show_stations(root, s->right);
}

void free_stations(station *s) { //frees the memory
    if (!s) return;
    free_stations(s->left);
    free_stations(s->right);
    free(s);
}

/*
 *               1
 *         2           3
 *       4   5       6   7
 *      8 9  10     11
 * an example of the structure */
station *station_by_id[NB_NODES];

static void register_stations(station *s) { //fills the array of stations
    if (!s) return;
    station_by_id[s->id] = s;
    register_stations(s->left);
    register_stations(s->right);
}

station *build_station_tree(void) { //builds our map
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

//truck route
//position of where each node will be drawn
const point node_pos[NB_NODES] = {
    {0.591, 0.02},                                                         /* depot */
    {0.591, 0.22},                                                         /* 1 */
    {0.318, 0.44}, {0.864, 0.44},                                          /* 2, 3 */
    {0.136, 0.66}, {0.500, 0.66}, {0.773, 0.66}, {0.955, 0.66},            /* 4, 5, 6, 7 */
    {0.045, 0.88}, {0.227, 0.88}, {0.409, 0.88}, {0.682, 0.88}             /* 8, 9, 10, 11 */
};

//distance of each node to the parent node
static const int km_to_parent[NB_NODES] = {0, 4, 6, 4, 3, 5, 3, 2, 3, 2, 4, 3};


int station_needs_pickup(int node) { //checks if a station needs a pick up(bin is 90% full)
    if (node < 1 || node >= NB_NODES) return 0;     
    return city_kg[node] >= PICKUP_THRESHOLD * CITY_BIN_CAPACITY;
}


static int subtree_needs(station *s) { //checks if this tree or anything below it require a pick up
    if (!s) return 0;
    return station_needs_pickup(s->id) || subtree_needs(s->left) || subtree_needs(s->right);
}

static void add_node(route *r, int id) { //adds a tree to the route
    if (r->n < 64) r->nodes[r->n++] = id;
}

/* the truck is at s: go down into every child subtree that needs a pickup, then come back up */
static void walk(station *s, route *r) { //truck is at s,walk makes it go down into every subtree that needs a pcik up then come back up
    station *kids[2] = { s->left, s->right };
    for (int i = 0; i < 2; i++) {
        station *c = kids[i];
        if (!c || !subtree_needs(c)) continue;
        r->km += km_to_parent[c->id];  //goes down
        add_node(r, c->id);
        walk(c, r);
        r->km += km_to_parent[c->id];  //goes back up
        add_node(r, s->id);
    }
}

int plan_route(station *root, route *r) { //builds the path for our truck
    r->n = 0;
    r->km = 0;
    r->nb_stops = 0;
    for (int s = 1; s < NB_NODES; s++)
        if (station_needs_pickup(s)) r->nb_stops++;
    if (!r->nb_stops || !subtree_needs(root)) return 0;

    add_node(r, 0);
    r->km += km_to_parent[root->id];     //down
    add_node(r, root->id);
    walk(root, r);
    r->km += km_to_parent[root->id];     //up
    add_node(r, 0);
    return r->nb_stops;
}
float collect_at(int node) { //delivers the collected deposits
    float total = 0;
    if (node >= 1 && node < NB_NODES) {
        total = city_kg[node];
        city_kg[node] = 0;
    }
    printf("%.1f kg of unsorted trash brought to the center\n", total);
    return total;
}

void show_route(FILE *out, const route *r) { //prints our planned path
    fprintf(out, "Truck route (%.1f km): ", r->km);
    for (int i = 0; i < r->n; i++) {
        if (r->nodes[i] == 0) fprintf(out, "Depot");
        else fprintf(out, "S%d", r->nodes[i]);
        if (i < r->n - 1) fprintf(out, " -> ");
    }
    fprintf(out, "\n");
}
