#ifndef RECYCLING_H
#define RECYCLING_H

#include <stdio.h>
#include <stdbool.h>

// paramètres (modifiables)
#define NB_BINS 14            // nombre de bacs du centre
#define NB_NODES 12           // dépôt (0) + stations 1 à 11 ; taille des tableaux city_kg, station_by_id, node_pos
#define MAX_CLIENTS 100       // taille du tableau clients[]
#define MAX_DEPOSITS 100      // taille de l'historique de chaque client
#define PICKUP_THRESHOLD 0.9  // remplissage qui déclenche le camion (90 %)
#define CITY_BIN_CAPACITY 800 // capacité d'une poubelle de ville (kg) ; le camion part à 720 kg
#define SUS_WEIGHT_KG 200     // poids à partir duquel un dépôt est suspect
#define TREE_KG_CO2 21.0      // CO₂ absorbé par un arbre en un an

// arbre de décision
typedef struct Node
{
    const char *question; // const : chaîne littérale jamais modifiée
    struct Node *yes, *no;
    const char *category;
    int points;
} Node;

// dépôts et file
typedef struct
{
    int id;
    char type[20];
    double weight_kg;
    char date[11];
    int client_id;
} Deposit; // description d'un dépôt

// File : les dépôts arrivent en nombre inconnu et sont traités dans l'ordre (FIFO)
typedef struct waste_element
{
    Deposit e;
    struct waste_element *next;
} waste_element;

typedef struct
{
    waste_element *first, *last;
    int nb_values;
} waste;

// bacs (piles)
// Le dernier dépôt est au sommet (LIFO) ; push et pop en tête, en temps constant.
// current_kg et nb_value évitent de reparcourir la pile.
typedef struct bin_element
{
    int id;
    char name[20];
    float weight_kg;
    struct bin_element *next;
} bin_element;

typedef struct
{
    char name[20];
    bin_element *first;
    double current_kg, capacity_kg;
    unsigned nb_value;
} bin;

// clients
typedef struct
{
    int id;
    char name[32];
    double points;
    int nb_trash;
    Deposit Trash[MAX_DEPOSITS]; // accès direct par indice, sauvegarde d'un bloc dans clients.dat
} Client;

// Liste chaînée : nombre de dépôts bloqués imprévisible, et l'admin en retire au milieu
// (il suffit de changer un pointeur). reason garde le motif.
typedef struct suspect
{
    Deposit d;
    char reason[200];
    struct suspect *next;
} suspect;

// réseau de stations
typedef struct station
{
    int id;
    struct station *left, *right;
    int hasGateway;
} station;

typedef struct
{
    double x, y;
} point; // sépare la position dessinée de la station

typedef struct
{
    int nodes[64]; // trajet = liste ordonnée de stations
    int n;
    double km;
    int nb_stops;
} route;

// variables globales
extern int (*ask_hook)(const char *, const char *);
extern bin bins[NB_BINS];                // les 14 piles du centre
extern double processed_kg[NB_BINS];     // kg acceptés par bac (CO₂ global)
extern double city_kg[NB_NODES];         // kg par station (case 0 inutilisée : dépôt)
extern Client clients[MAX_CLIENTS];      // tous les clients
extern int nb_clients;                   // clients inscrits
extern station *station_by_id[NB_NODES]; // accès à une station par son id
extern station *station_by_id[NB_NODES];
extern const point node_pos[NB_NODES]; // positions de dessin (constantes)

// waste.c
int search(const char *k, Node *root);               // points de la catégorie k (0 si absente)
Node *find_leaf(Node *root, const char *cat);        // feuille d'une catégorie
Node *lca(Node *root, Node *p, Node *q);             // plus proche ancêtre commun
Node *common_parent(const char *t1, const char *t2); // idem avec deux catégories (ex. « Plastic Metal »)
void load_answers(void);                             // lit answers.txt
int lookup_answer(const char *q, const char *item);  // réponse enregistrée (1/0) ou -1
int ask(const char *q, const char *item);            // ask_hook, sinon réponse enregistrée, sinon console
Node *classify(const char *item);                    // descend dans l'arbre, renvoie la feuille

void init_waste(waste *w);         // file vide
bool is_emptywaste(waste *w);      // vrai si vide
void enqueue(waste *w, Deposit d); // ajoute en queue
Deposit dequeue(waste *w);         // retire en tête
void free_waste(waste *w);         // libère

void init_bins(void);                // crée les 14 bacs
bin *find_bin(const char *name);     // bac d'une catégorie
bool push(bin *b, int id, float kg); // empile ; false si plein
float pop(bin *b);                   // retire le dernier dépôt
float empty_bin(bin *b);             // vide le bac, renvoie les kg
void recycle_all(void);              // vide tous les bacs non vides
int process_bins(void);              // vide les bacs presque pleins, renvoie combien
void free_bins(void);                // libère les piles
void show_bins(FILE *out);           // affiche (écran ou fichier)

int find_client(int id);      // indice du client, ou -1
int create_client(int id);    // crée un client (indice ou -1)
int register_client(int id);  // trouve ou crée
void show_clients(FILE *out); // affiche les clients

void add_suspect(Deposit d, const char *reason);    // met un dépôt en attente
const char *check_suspicious(Client *c, Deposit d); // raison si suspect (≥ 200 kg ou 3 dépôts identiques de suite), sinon NULL
void show_suspects(FILE *out);                      // affichage
void free_suspects(void);                           // libération
int approve_suspect(int id);                        // décisions de l'admin (1 = succès)
int reject_suspect(int id);

void show_co2(FILE *out);                    // CO₂ économisé au total
double client_co2(Client *c);                // CO₂ économisé par un client
int show_warnings(FILE *out, int client_id); // dépôts en attente d'un client, renvoie leur nombre
void process_deposit(Deposit d);             // voir la remarque plus bas
void process_queue(waste *w);                // traite chaque dépôt de la file

int load_deposits(waste *w, const char *file); // lit deposits.txt dans la file
int read_sensors(const char *file);            // lit sensors.txt, remplit city_kg
// fichier binaire clients.dat
int save_clients(const char *file);
int load_clients(const char *file);
// fichier bins.txt
int save_bins(const char *file);
int load_bins(const char *file);
// fichier suspects.txt
int save_suspects(const char *file);
int load_suspects(const char *file);
int write_report(const char *file); // écrit report.txt

// network.c
station *new_station(int id, station *righty, station *lefty); // crée un nœud avec ses fils
int min_Gateway(station *s);                                   // nombre minimum de passerelles, et placement
int has_Gateaway(station *s);                                  // 1 si passerelle
int is_covered(station *s, station *x);                        // x couverte par la passerelle de s ?
void show_stations(station *root, station *s);                 // affichage
void free_stations(station *s);                                // libération
station *build_station_tree(void);                             // arbre des 11 stations
int station_needs_pickup(int node);                            // vrai si > 90 %
int plan_route(station *root, route *r);                       // trajet du camion, 0 si rien à ramasser
float collect_at(int node);                                    // vide la poubelle, renvoie les kg
void show_route(FILE *out, const route *r);                    // affiche le trajet

#endif
