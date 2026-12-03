#ifndef RECYCLING_H
#define RECYCLING_H

#include <stdbool.h>
#include <stdio.h>

/* ---- config ---- */
#define MAX_DEPOSITS 100
#define MAX_CLIENTS 50
#define NB_BINS 14
#define NB_NODES 12          /* node 0 = depot, 1..11 = stations */
#define SUS_WEIGHT_KG 50.0   /* a single deposit this heavy gets flagged */
#define TREE_KG_CO2 21.0     /* one tree absorbs ~21 kg CO2 per year */
#define PICKUP_THRESHOLD 0.9 /* a bin this full (fraction) needs a pickup */

#define FILE_DEPOSITS "deposits.txt"
#define FILE_SENSORS  "sensors.txt"
#define FILE_CLIENTS  "clients.dat"
#define FILE_REPORT   "report.txt"

/* ---- types ---- */

typedef struct {
    int id;
    char type[20];
    double weight_kg;
    char date[11];
    int client_id;
} Deposit; /* history of each client */

typedef struct {
    int id;
    char name[50];
    double points;
    int nb_trash;                  /* number of deposits stored */
    Deposit Trash[MAX_DEPOSITS];
} Client;

/* ---- decision_tree ---- */
/* question nodes have a question, leaves have category + points */
typedef struct Node {
    char *question;
    struct Node *yes;
    struct Node *no;
    char *category;
    int points;
} Node;

int search(const char *k, Node *root);          /* points of a type (0 if not found) */
Node *find_leaf(Node *root, const char *cat);   /* leaf with this category (NULL if none) */
Node *lca(Node *root, Node *p, Node *q);        /* lowest common ancestor */
Node *common_parent(const char *t1, const char *t2);

extern int (*ask_hook)(const char *q, const char *item);  /* the GUI plugs a dialog in here */
int ask(const char *q, const char *item);
Node *classify(const char *item);

/* ---- waste_queue ---- */

/* waste queue (FIFO): what clients bring, first in = first analyzed */
typedef struct waste_element {
    Deposit e;
    struct waste_element *next;
} waste_element;

typedef struct {
    waste_element *first;
    waste_element *last;
    unsigned nb_values;
} waste;

void init_waste(waste *w);
bool is_emptywaste(waste *w);
void enqueue(waste *w, Deposit d);
Deposit dequeue(waste *w);
void free_waste(waste *w);

/* ---- bins ---- */

/* bin = stack (LIFO), one per trash type */
typedef struct bin_element {
    int id;
    char name[50];
    float weight_kg;
    struct bin_element *next;
} bin_element;

typedef struct {
    char name[50];
    bin_element *first;
    double current_kg;
    unsigned nb_value;
    double capacity_kg;
} bin;

extern bin bins[NB_BINS];
extern double processed_kg[NB_BINS];   /* total kg accepted per bin (for CO2) */

void init_bins(void);
bin *find_bin(const char *name);
bool push(bin *b, int id, float kg);
float pop(bin *b);                     /* check b->first != NULL before calling */
float empty_bin(bin *b);
void recycle_all(void);
void show_bins(FILE *out);
void free_bins(void);

/* ---- clients ---- */

extern Client clients[MAX_CLIENTS];
extern int nb_clients;

int find_client(int id);
int create_client(int id);
void show_clients(FILE *out);

/* ---- suspects ---- */

/* suspicious deposits log (linked list, newest first) */
typedef struct suspect {
    Deposit d;
    char reason[40];
    struct suspect *next;
} suspect;

void add_suspect(Deposit d, const char *reason);
const char *check_suspicious(Client *c, Deposit d);  /* reason, or NULL if normal */
void show_suspects(FILE *out);
void free_suspects(void);
int approve_suspect(int id);
int reject_suspect(int id);

/* ---- co2 ---- */

void show_co2(FILE *out);

/* ---- processing ---- */

void process_deposit(Deposit d);
void process_queue(waste *w);

/* ---- files ---- */

int load_deposits(waste *w, const char *file);
int read_sensors(const char *file);
int save_clients(const char *file);
int load_clients(const char *file);
int write_report(const char *file);
int save_bins(const char *file);
int load_bins(const char *file);
int save_suspects(const char *file);
int load_suspects(const char *file);

/* ---- stations ---- */

/* station network (binary tree with gateways) */
typedef struct station {
    int id;
    int hasGateway;
    int covered;
    struct station *left;
    struct station *right;
} station;

extern station *station_by_id[NB_NODES];

station *new_station(int id, station *righty, station *lefty);  /* right first, then left */
int min_Gateway(station *s);
int has_Gateaway(station *s);
int is_covered(station *s, station *x);
void show_stations(station *root, station *s);
void free_stations(station *s);
station *build_station_tree(void);

/* ---- route ---- */

typedef struct { double x, y; } point;

/* where each node is drawn (0..1), indexed by station id */
extern const point node_pos[NB_NODES];

typedef struct {
    int nodes[64];    /* full path, depot first and last */
    int n;
    double km;
    int nb_stops;     /* stations that need a pickup */
} route;

int station_needs_pickup(int node);
int plan_route(station *root, route *r);
float collect_at(int node);
#ifndef NB_NODES
#define NB_NODES 12
#endif
#ifndef PICKUP_THRESHOLD
#define PICKUP_THRESHOLD 0.9
#endif
#ifndef SUS_WEIGHT_KG
#define SUS_WEIGHT_KG 200
#endif
#ifndef TREE_KG_CO2
#define TREE_KG_CO2 21
#endif
extern int (*ask_hook)(const char *, const char *);
void show_route(FILE *out, const route *r);

#endif
