#ifndef RECYCLING_H
#define RECYCLING_H

#include <stdio.h>
#include <stdbool.h>

/* ---------- settings (change to taste) ---------- */
#define NB_BINS 14            /*nombre de bacs du centre*/
#define NB_NODES 12           /* le dépôt (numéro 0) et les stations 1 à 11. Elle sert de taille aux tableaux city_kg, station_by_id et node_pos */
#define MAX_CLIENTS 100       /*taille du tableau clients[]*/
#define MAX_DEPOSITS 100      /* taille de l'historique de chaque client */
#define PICKUP_THRESHOLD 0.9  /* niveau de remplissage qui déclenche le camion (90 %)*/
#define CITY_BIN_CAPACITY 800 /* capacité de chaque poubelle de ville en kg. Le camion part donc à 0,9 × 800 = 720 kg */
#define SUS_WEIGHT_KG 200     /* à partir de ce poids, un dépôt est mis en attente comme suspect */
#define TREE_KG_CO2 21.0      /* CO₂ absorbé par un arbre en un an. Les « arbres équivalents » valent le CO₂ divisé par 21 */

/* ---------- decision tree ---------- */
typedef struct Node
{
    const char *question; /*Il est const char * parce qu'il pointe vers une chaîne littérale qu'on ne modifie jamais*/
    struct Node *yes, *no;
    const char *category;
    int points;
} Node;

/* ---------- deposits and queue ---------- */
typedef struct
{
    int id;
    char type[20];
    double weight_kg;
    char date[11];
    int client_id;
} Deposit; /*description d'un dépot*/
/*Pourquoi File?
       Les dépôts arrivent en nombre inconnu et doivent être traités dans l'ordre d'arrivée (FIFO, comme une file d'attente)*/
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

/* ---------- bins (piles) ---------- */
/*Un bac se remplit par le dessus : le dernier dépôt est au sommet (LIFO). push et pop se font en tête, donc en temps constant. current_kg et nb_value sont stockés pour connaître le remplissage sans reparcourir la pile*/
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

/* ---------- clients ---------- */
typedef struct
{
    int id;
    char name[32];
    double points;
    int nb_trash;
    Deposit Trash[MAX_DEPOSITS]; /*Le tableau donne un accès direct par indice et une taille fixe, ce qui permet de sauvegarder les clients d'un seul bloc dans clients.dat*/
} Client;
/*Le nombre de dépôts bloqués est imprévisible, et l'admin en retire au milieu de la liste (approuver ou rejeter par id). Avec une liste, il suffit de modifier un pointeur, alors qu'un tableau obligerait à décaler les éléments
     Le champ reason conserve le motif pour l'afficher.*/
typedef struct suspect
{
    Deposit d;
    char reason[200];
    struct suspect *next;
} suspect;

/* ---------- station network ---------- */
typedef struct station
{
    int id;
    struct station *left, *right;
    int hasGateway;
} station;

typedef struct
{
    double x, y;
} point; /*séparer où la station est dessinée de ce qu'elle es*/

typedef struct
{
    int nodes[64]; /*Un trajet est une liste ordonnée de stations --> tableau*/
    int n;
    double km;
    int nb_stops;
} route;

/* ---------- globals ---------- */
extern int (*ask_hook)(const char *, const char *);
extern bin bins[NB_BINS];                /*les 14 piles du centre*/
extern double processed_kg[NB_BINS];     /*kg acceptés par bac au total. Ce cumul sert au calcul du CO₂ global*/
extern double city_kg[NB_NODES];         /* kg dans la poubelle de chaque station (la case 0 est inutilisée, c'est le dépôt) */
extern Client clients[MAX_CLIENTS];      /*tous les clients*/
extern int nb_clients;                   /*combien sont réellement inscrits*/
extern station *station_by_id[NB_NODES]; /*pointeurs vers chaque station, pour y accéder par son id sans parcourir l'arbre*/
extern station *station_by_id[NB_NODES];
extern const point node_pos[NB_NODES]; /*positions de dessin (const : elles ne changent jamais)*/

/* ---------- waste.c ---------- */
int search(const char *k, Node *root);               /*cherche la catégorie k dans l'arbre et renvoie ses points (0 si elle n'existe pas)*/
Node *find_leaf(Node *root, const char *cat);        /*renvoie la feuille d'une catégorie*/
Node *lca(Node *root, Node *p, Node *q);             /*trouve le plus proche ancêtre commun de deux nœuds*/
Node *common_parent(const char *t1, const char *t2); /*la même chose à partir de deux noms de catégories. Elle sert aux objets composés comme « Plastic Metal » : on s'arrête à la question qui les sépare*/
void load_answers(void);                             /*lit answers.txt en mémoire.*/
int lookup_answer(const char *q, const char *item);  /*renvoie la réponse enregistrée (1 pour oui, 0 pour non) ou -1 si elle n'existe pas.*/
int ask(const char *q, const char *item);            /*pose la question. Elle utilise ask_hook s'il existe, sinon la réponse enregistrée, sinon la console*/
Node *classify(const char *item);                    /*descend dans l'arbre pour un objet et renvoie la feuille trouvée*/

void init_waste(waste *w);         /*initialise une file vide*/
bool is_emptywaste(waste *w);      /*vrai si la file est vide*/
void enqueue(waste *w, Deposit d); /*ajoute à la queue*/
Deposit dequeue(waste *w);         /*retire de la tête et renvoie le dépôt*/
void free_waste(waste *w);         /*libérer*/

void init_bins(void);                /*crée les 14 bacs avec leurs noms et capacités*/
bin *find_bin(const char *name);     /*renvoie un pointeur vers le bac d'une catégorie*/
bool push(bin *b, int id, float kg); /*empile un dépôt. Elle renvoie false si le bac est plein*/
float pop(bin *b);                   /*retire le dernier dépôt et renvoie son poids*/
float empty_bin(bin *b);             /*vide le bac et renvoie les kg recyclés*/
void recycle_all(void);              /*vide tous les bacs non vides*/
int process_bins(void);              /*vide seulement les bacs presque pleins et renvoie combien*/
void free_bins(void);                /*libère la mémoire des piles*/
void show_bins(FILE *out);           /*affiche les bacs. Le paramètre FILE * permet d'écrire à l'écran (stdout) comme dans un fichier*/

int find_client(int id);      /*renvoie l'indice du client dans le tableau, ou -1*/
int create_client(int id);    /*crée un client et renvoie son indice (ou -1 en cas d'échec)*/
int register_client(int id);  /*le trouve s'il existe, sinon le crée*/
void show_clients(FILE *out); /*affiche les clients*/

void add_suspect(Deposit d, const char *reason);    /*met un dépôt en attente avec sa raison*/
const char *check_suspicious(Client *c, Deposit d); /*renvoie la raison si le dépôt est suspect (poids supérieur ou égal à 200 kg, ou trois dépôts identiques de suite), sinon NULL*/
void show_suspects(FILE *out);                      /*affichage */
void free_suspects(void);                           /*libération*/
int approve_suspect(int id);                        /*décisions de l'admin, qui renvoient 1 en cas de succès.*/
int reject_suspect(int id);

void show_co2(FILE *out);                    /*CO₂ économisé au total*/
double client_co2(Client *c);                /*CO₂ économisé par un client*/
int show_warnings(FILE *out, int client_id); /*affiche les dépôts en attente d'un client et renvoie leur nombre*/
void process_deposit(Deposit d);             /*voir la remarque plus bas*/
void process_queue(waste *w);                /*vide la file en traitant chaque dépôt*/

int load_deposits(waste *w, const char *file); /*lit deposits.txt dans la file et renvoie le nombre de dépôts.*/
int read_sensors(const char *file);            /*lit sensors.txt et remplit city_kg*/
/*Traitement fichier binaire clients.dat*/
int save_clients(const char *file);
int load_clients(const char *file);
/*Traitement fichier bins.txt*/
int save_bins(const char *file);
int load_bins(const char *file);
/*Traitement fichier suspects.txt*/
int save_suspects(const char *file);
int load_suspects(const char *file);
int write_report(const char *file); /*écrit report.txt*/

/* ---------- network.c ---------- */
station *new_station(int id, station *righty, station *lefty); /*crée un nœud avec ses deux fils*/
int min_Gateway(station *s);                                   /*calcule le nombre minimum de passerelles et les place.*/
int has_Gateaway(station *s);                                  /*renvoie 1 si la station a une passerelle*/
int is_covered(station *s, station *x);                        /*indique si x est couverte par la passerelle de s*/
void show_stations(station *root, station *s);                 /*affichage*/
void free_stations(station *s);                                /*libération*/
station *build_station_tree(void);                             /*construit l'arbre des 11 stations*/
int station_needs_pickup(int node);                            /*vrai si la station dépasse le seuil de 90 %.*/
int plan_route(station *root, route *r);                       /*calcule le trajet du camion. Elle renvoie 0 s'il n'y a rien à ramasser*/
float collect_at(int node);                                    /*vide la poubelle de la station et renvoie les kg ramassés*/
void show_route(FILE *out, const route *r);                    /*affiche le trajet*/

#endif
