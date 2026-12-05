#ifndef RECYCLING_H
#define RECYCLING_H

#include <stdio.h>
#include <stdbool.h>

/* ---------- settings (change to taste) ---------- */
#define NB_BINS          14
#define NB_NODES         12      /* depot (0) + stations 1..11 */
#define MAX_CLIENTS      100
#define MAX_DEPOSITS     100     /* history per client */
#define PICKUP_THRESHOLD 0.9     /* bin fill level that triggers a pickup */
#define CITY_BIN_CAPACITY 800    /* kg, every city bin has the same size */
#define SUS_WEIGHT_KG    200     /* deposits at or above this are put on hold */
#define TREE_KG_CO2      21.0    /* kg of CO2 absorbed by one tree in a year */

/* ---------- decision tree ---------- */
typedef struct Node {
    const char *question;
    struct Node *yes, *no;
    const char *category;
    int points;
} Node;

/* ---------- deposits and queue ---------- */
typedef struct {
    int id;
    char type[20];
    double weight_kg;
    char date[11];
    int client_id;
} Deposit;

typedef struct waste_element {
    Deposit e;
    struct waste_element *next;
} waste_element;

typedef struct {
    waste_element *first, *last;
    int nb_values;
} waste;

/* ---------- bins (stacks) ---------- */
typedef struct bin_element {
    int id;
    char name[20];
    float weight_kg;
    struct bin_element *next;
} bin_element;

typedef struct {
    char name[20];
    bin_element *first;
    double current_kg, capacity_kg;
    unsigned nb_value;
} bin;

/* ---------- clients ---------- */
typedef struct {
    int id;
    char name[32];
    double points;
    int nb_trash;
    Deposit Trash[MAX_DEPOSITS];
} Client;

typedef struct suspect {
    Deposit d;
    char reason[200];
    struct suspect *next;
} suspect;

/* ---------- station network ---------- */
typedef struct station {
    int id;
    struct station *left, *right;
    int hasGateway;
} station;

typedef struct { double x, y; } point;

typedef struct {
    int nodes[64];
    int n;
    double km;
    int nb_stops;
} route;

/* ---------- globals ---------- */
extern int (*ask_hook)(const char *, const char *);
extern bin bins[NB_BINS];
extern double processed_kg[NB_BINS];
extern double city_kg[NB_NODES];                  /* kg in the city bin of each station (index 0 unused) */
extern Client clients[MAX_CLIENTS];
extern int nb_clients;
extern station *station_by_id[NB_NODES];
extern const point node_pos[NB_NODES];

/* ---------- waste.c ---------- */
int   search(const char *k, Node *root);
Node *find_leaf(Node *root, const char *cat);
Node *lca(Node *root, Node *p, Node *q);
Node *common_parent(const char *t1, const char *t2);
void  load_answers(void);
int   lookup_answer(const char *q, const char *item);
int   ask(const char *q, const char *item);
Node *classify(const char *item);

void  init_waste(waste *w);
bool  is_emptywaste(waste *w);
void  enqueue(waste *w, Deposit d);
Deposit dequeue(waste *w);
void  free_waste(waste *w);

void  init_bins(void);
bin  *find_bin(const char *name);
bool  push(bin *b, int id, float kg);
float pop(bin *b);
float empty_bin(bin *b);
void  recycle_all(void);
int   process_bins(void);                          /* empties the category bins that are nearly full */
void  free_bins(void);
void  show_bins(FILE *out);

int   find_client(int id);
int   create_client(int id);
int   register_client(int id);
void  show_clients(FILE *out);

void  add_suspect(Deposit d, const char *reason);
const char *check_suspicious(Client *c, Deposit d);
void  show_suspects(FILE *out);
void  free_suspects(void);
int   approve_suspect(int id);
int   reject_suspect(int id);

void  show_co2(FILE *out);
double client_co2(Client *c);                     /* kg of CO2 saved by one client */
int   show_warnings(FILE *out, int client_id);          /* prints the client's deposits on hold, returns how many */
void  process_deposit(Deposit d);
void  process_queue(waste *w);

int   load_deposits(waste *w, const char *file);
int   read_sensors(const char *file);
int   save_clients(const char *file);
int   load_clients(const char *file);
int   save_bins(const char *file);
int   load_bins(const char *file);
int   save_suspects(const char *file);
int   load_suspects(const char *file);
int   write_report(const char *file);

/* ---------- network.c ---------- */
station *new_station(int id, station *righty, station *lefty);
int   min_Gateway(station *s);
int   has_Gateaway(station *s);
int   is_covered(station *s, station *x);
void  show_stations(station *root, station *s);
void  free_stations(station *s);
station *build_station_tree(void);
int   station_needs_pickup(int node);
int   plan_route(station *root, route *r);
float collect_at(int node);
void  show_route(FILE *out, const route *r);

#endif
