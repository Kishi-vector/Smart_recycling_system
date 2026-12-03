#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "recycling.h"

/* ================= DECISION TREE ================= */
/* ---- leaves ---- */
static Node radioactive = {NULL, NULL, NULL, "Radioactive", 20};
static Node biomedical = {NULL, NULL, NULL, "Biomedical", 20};
static Node chemical = {NULL, NULL, NULL, "Chemical", 18};

static Node ewaste = {NULL, NULL, NULL, "E-waste", 15};
static Node metal = {NULL, NULL, NULL, "Metal", 12};
static Node glass = {NULL, NULL, NULL, "Glass", 8};
static Node plastic = {NULL, NULL, NULL, "Plastic", 10};
static Node textile = {NULL, NULL, NULL, "Textile", 6};
static Node construction = {NULL, NULL, NULL, "Construction", 4};
static Node garden = {NULL, NULL, NULL, "Garden", 5};
static Node food = {NULL, NULL, NULL, "Food waste", 5};
static Node general = {NULL, NULL, NULL, "General waste", 0};
static Node cardboard = {NULL, NULL, NULL, "Cardboard", 7};
static Node paper = {NULL, NULL, NULL, "Paper", 7};

/* ---- question nodes ---- */
static Node thick = {"Thick?", &cardboard, &paper, NULL, 0};
static Node greasy = {"Greasy?", &general, &thick, NULL, 0}; /* greasy paper cant be recycled */
static Node paperlike = {"Paper-like?", &greasy, &general, NULL, 0};

static Node gardenq = {"Garden?", &garden, &food, NULL, 0};
static Node foodplant = {"Food/plant?", &gardenq, &paperlike, NULL, 0};

static Node constructionq = {"Construction?", &construction, &foodplant, NULL, 0};
static Node cloth = {"Cloth?", &textile, &constructionq, NULL, 0};

static Node plasticq = {"Plastic?", &plastic, &cloth, NULL, 0};
static Node glassq = {"Glass?", &glass, &plasticq, NULL, 0};
static Node metalq = {"Metal?", &metal, &glassq, NULL, 0};

static Node electronic = {"Electronic?", &ewaste, &metalq, NULL, 0};

static Node medical = {"Medical?", &biomedical, &chemical, NULL, 0};
static Node radioactiveq = {"Radioactive?", &radioactive, &medical, NULL, 0};

static Node decision_root = {"Hazardous?", &radioactiveq, &electronic, NULL, 0};

int search(const char *k, Node *root) {
    if (root == NULL) return 0;
    if (root->category && !strcmp(root->category, k)) return root->points;
    int r = search(k, root->yes);
    if (r) return r;
    return search(k, root->no);
}

Node *find_leaf(Node *root, const char *cat) {
    if (!root) return NULL;
    if (root->category && !strcmp(root->category, cat)) return root;
    Node *l = find_leaf(root->yes, cat);
    return l ? l : find_leaf(root->no, cat);
}

/* lowest common ancestor (for mixed deposits) */
Node *lca(Node *root, Node *p, Node *q) {
    if (!root || root == p || root == q) return root;
    Node *l = lca(root->yes, p, q);
    Node *r = lca(root->no, p, q);
    if (l && r) return root;
    return l ? l : r;
}

Node *common_parent(const char *t1, const char *t2) {
    Node *p = find_leaf(&decision_root, t1);
    Node *q = find_leaf(&decision_root, t2);
    return (p && q) ? lca(&decision_root, p, q) : NULL;
}

int (*ask_hook)(const char *q, const char *item) = NULL;

int ask(const char *q, const char *item) {
    if (ask_hook) return ask_hook(q, item);
    char c = 'n';
    printf("%s: %s (y/n): ", item, q);
    if (scanf(" %c", &c) != 1) return 0;
    return c == 'y' || c == 'Y';
}

/* official type name -> straight to its leaf, otherwise ask yes/no questions */
Node *classify(const char *item) {
    Node *leaf = find_leaf(&decision_root, item);
    if (leaf) return leaf;
    Node *n = &decision_root;
    while (n->question)
        n = ask(n->question, item) ? n->yes : n->no;
    return n;
}

/* ================= WASTE QUEUE (FIFO) ================= */
void init_waste(waste *w) {
    w->first = NULL;
    w->last = NULL;
    w->nb_values = 0;
}
bool is_emptywaste(waste *w) {
    return w->nb_values == 0;
}
void enqueue(waste *w, Deposit d) {
    waste_element *k = malloc(sizeof(waste_element));
    if (!k) return;
    k->e = d;
    k->next = NULL;
    if (!w->first) w->first = k;
    else w->last->next = k;
    w->last = k;
    w->nb_values++;
}
Deposit dequeue(waste *w) {
    Deposit empty = {0};
    if (is_emptywaste(w)) return empty;
    waste_element *x = w->first;
    Deposit d = x->e;
    w->first = w->first->next;
    free(x);
    w->nb_values--;
    if (!w->first) w->last = NULL;
    return d;
}

/* ================= BINS (LIFO) ================= */
bin bins[NB_BINS];
double processed_kg[NB_BINS];

static void init_bin(bin *b, const char *name, double capacity) {
    strncpy(b->name, name, sizeof(b->name) - 1);
    b->name[sizeof(b->name) - 1] = '\0';
    b->first = NULL;
    b->current_kg = 0;
    b->nb_value = 0;
    b->capacity_kg = capacity;
}

void init_bins(void) {
    init_bin(&bins[0],  "Plastic",       500);
    init_bin(&bins[1],  "Glass",         500);
    init_bin(&bins[2],  "Paper",         400);
    init_bin(&bins[3],  "Cardboard",     400);
    init_bin(&bins[4],  "Metal",         600);
    init_bin(&bins[5],  "E-waste",       300);
    init_bin(&bins[6],  "Textile",       300);
    init_bin(&bins[7],  "Construction", 1000);
    init_bin(&bins[8],  "Garden",        800);
    init_bin(&bins[9],  "Food waste",    800);
    init_bin(&bins[10], "General waste", 1000);
    init_bin(&bins[11], "Chemical",      200);
    init_bin(&bins[12], "Biomedical",    100);
    init_bin(&bins[13], "Radioactive",    50);
}

bin *find_bin(const char *name) {
    for (int i = 0; i < NB_BINS; i++)
        if (!strcmp(bins[i].name, name)) return &bins[i];
    return NULL;
}

bool push(bin *b, int id, float kg) {
    if (b->current_kg + kg > b->capacity_kg) return false;
    bin_element *e = malloc(sizeof(bin_element));
    if (!e) return false;
    e->id = id;
    strcpy(e->name, b->name);
    e->weight_kg = kg;
    e->next = b->first;
    b->first = e;
    b->current_kg += kg;
    b->nb_value++;
    return true;
}

float pop(bin *b) {            /* check b->first != NULL before calling */
    bin_element *e = b->first;
    float kg = e->weight_kg;
    b->first = e->next;
    b->current_kg -= kg;
    b->nb_value--;
    free(e);
    return kg;
}

/* empty one bin, last in = first out (also resets bins whose level came from a sensor) */
float empty_bin(bin *b) {
    float freed = b->current_kg;
    printf("%s (LIFO):", b->name);
    while (b->first) {
        int id = b->first->id;
        float kg = pop(b);
        printf(" #%d(%.1fkg)", id, kg);
    }
    b->current_kg = 0;
    printf(" -> %.1f kg collected\n", freed);
    return freed;
}

void recycle_all(void) {
    for (int i = 0; i < NB_BINS; i++)
        if (bins[i].first || bins[i].current_kg > 0) empty_bin(&bins[i]);
}

void show_bins(FILE *out) {
    for (int i = 0; i < NB_BINS; i++)
        fprintf(out, "%-14s %7.2f / %7.2f kg (%5.1f%%), %u item(s)\n",
                bins[i].name, bins[i].current_kg, bins[i].capacity_kg,
                100.0 * bins[i].current_kg / bins[i].capacity_kg, bins[i].nb_value);
}

/* ================= CLIENTS ================= */
Client clients[MAX_CLIENTS];
int nb_clients = 0;

int find_client(int id) {
    for (int i = 0; i < nb_clients; i++)
        if (clients[i].id == id) return i;
    return -1;
}

int create_client(int id) {
    if (nb_clients >= MAX_CLIENTS) return -1;
    Client *c = &clients[nb_clients];
    memset(c, 0, sizeof(Client));
    c->id = id;
    sprintf(c->name, "Client%d", id);
    return nb_clients++;
}

void show_clients(FILE *out) {
    for (int i = 0; i < nb_clients; i++)
        fprintf(out, "#%d %-10s %6.1f pts, %d deposit(s)\n",
                clients[i].id, clients[i].name, clients[i].points, clients[i].nb_trash);
}

/* ================= SUSPICIOUS DEPOSITS (on hold) ================= */
static suspect *sus_log = NULL;

void add_suspect(Deposit d, const char *reason) {
    suspect *s = malloc(sizeof(suspect));
    if (!s) return;
    s->d = d;
    strncpy(s->reason, reason, sizeof(s->reason) - 1);
    s->reason[sizeof(s->reason) - 1] = '\0';
    s->next = sus_log;
    sus_log = s;
}

/* returns the reason, or NULL if the deposit looks normal */
const char *check_suspicious(Client *c, Deposit d) {
    if (d.weight_kg >= SUS_WEIGHT_KG) return "very heavy deposit";
    int n = c->nb_trash;
    if (n >= 2 &&
        !strcmp(c->Trash[n-1].type, d.type) && c->Trash[n-1].weight_kg == d.weight_kg &&
        !strcmp(c->Trash[n-2].type, d.type) && c->Trash[n-2].weight_kg == d.weight_kg)
        return "repeated identical deposits";
    return NULL;
}

void show_suspects(FILE *out) {
    if (!sus_log) { fprintf(out, "(none)\n"); return; }
    for (suspect *s = sus_log; s; s = s->next)
        fprintf(out, "deposit #%d, client %d, %s %.1f kg: %s\n",
                s->d.id, s->d.client_id, s->d.type, s->d.weight_kg, s->reason);
}

void free_suspects(void) {
    while (sus_log) {
        suspect *t = sus_log;
        sus_log = sus_log->next;
        free(t);
    }
}

/* ================= CO2 ================= */
/* kg of CO2 saved per kg recycled, same order as init_bins() (rough estimates) */
static const double co2_per_kg[NB_BINS] = {
    1.5,  /* Plastic */   0.3,  /* Glass */         1.0,  /* Paper */
    0.9,  /* Cardboard */ 4.0,  /* Metal */         2.0,  /* E-waste */
    3.0,  /* Textile */   0.05, /* Construction */  0.1,  /* Garden */
    0.5,  /* Food waste */0.0,  /* General waste */ 0.0,  /* Chemical */
    0.0,  /* Biomedical */0.0   /* Radioactive */
};

void show_co2(FILE *out) {
    double total = 0;
    for (int i = 0; i < NB_BINS; i++) total += processed_kg[i] * co2_per_kg[i];
    fprintf(out, "CO2 saved: %.1f kg = %.1f tree-years\n", total, total / TREE_KG_CO2);
}

/* ================= PROCESSING ================= */
void process_deposit(Deposit d) {
    int idx = find_client(d.client_id);
    if (idx < 0) idx = create_client(d.client_id);
    if (idx < 0) { printf("Client table full, deposit %d skipped.\n", d.id); return; }
    Client *c = &clients[idx];

    Node *leaf = classify(d.type);
    strncpy(d.type, leaf->category, sizeof(d.type) - 1);
    d.type[sizeof(d.type) - 1] = '\0';

    /* suspicious -> on hold: only logged, not binned, no points, not in history */
    const char *why = check_suspicious(c, d);
    if (why) {
        add_suspect(d, why);
        printf("[SUSPECT] deposit %d put on hold: %s\n", d.id, why);
        return;
    }

    bin *b = find_bin(leaf->category);
    if (!b || !push(b, d.id, (float)d.weight_kg)) {
        printf("[ALERT] bin %s is full, deposit %d rejected\n", leaf->category, d.id);
        return;
    }
    processed_kg[b - bins] += d.weight_kg;
    if (b->current_kg >= 0.9 * b->capacity_kg)
        printf("[ALERT] bin %s is over 90%% full (%.1f / %.1f kg)\n", b->name, b->current_kg, b->capacity_kg);

    c->points += leaf->points;
    if (c->nb_trash < MAX_DEPOSITS) c->Trash[c->nb_trash++] = d;
    else printf("History full for client %d.\n", c->id);
}

void process_queue(waste *w) {
    int n = 0;
    while (!is_emptywaste(w)) {
        process_deposit(dequeue(w));
        n++;
    }
    printf("%d deposit(s) processed.\n", n);
}

/* ================= FILES ================= */
/* deposits.txt line: id type weight date client_id   (use _ for spaces: Food_waste) */
int load_deposits(waste *w, const char *file) {
    FILE *f = fopen(file, "r");
    if (!f) { printf("Cannot open %s\n", file); return 0; }
    Deposit d;
    int n = 0;
    while (fscanf(f, "%d %19s %lf %10s %d", &d.id, d.type, &d.weight_kg, d.date, &d.client_id) == 5) {
        for (char *p = d.type; *p; p++) if (*p == '_') *p = ' ';
        enqueue(w, d);
        n++;
    }
    fclose(f);
    return n;
}

/* sensors.txt line: bin name, then kg (e.g. "Glass 92.0" or "Food waste 40") */
int read_sensors(const char *file) {
    FILE *f = fopen(file, "r");
    if (!f) { printf("Cannot open %s\n", file); return 0; }
    char line[100];
    int n = 0;
    while (fgets(line, sizeof(line), f)) {
        char *sp = strrchr(line, ' ');
        if (!sp) continue;
        *sp = '\0';
        double kg = atof(sp + 1);
        bin *b = find_bin(line);
        if (!b) continue;
        b->current_kg = kg;
        n++;
        if (kg >= 0.9 * b->capacity_kg)
            printf("[SENSOR ALERT] bin %s is over 90%% full (%.1f / %.1f kg)\n", b->name, kg, b->capacity_kg);
    }
    fclose(f);
    return n;
}

int save_clients(const char *file) {
    FILE *f = fopen(file, "wb");
    if (!f) { printf("Cannot write %s\n", file); return 0; }
    fwrite(&nb_clients, sizeof(int), 1, f);
    int w = (int)fwrite(clients, sizeof(Client), nb_clients, f);
    fclose(f);
    return w == nb_clients;
}

int load_clients(const char *file) {
    FILE *f = fopen(file, "rb");
    if (!f) return 0;   /* first run, no file yet */
    int n = 0;
    if (fread(&n, sizeof(int), 1, f) != 1 || n < 0 || n > MAX_CLIENTS) {
        printf("%s is invalid or corrupted.\n", file);
        fclose(f);
        return 0;
    }
    nb_clients = (int)fread(clients, sizeof(Client), n, f);
    fclose(f);
    return nb_clients;
}

int write_report(const char *file) {
    FILE *f = fopen(file, "w");
    if (!f) { printf("Cannot write %s\n", file); return 0; }
    fprintf(f, "===== RECYCLING CENTER REPORT =====\n\n--- Bins ---\n");
    show_bins(f);
    fprintf(f, "\n--- Clients ---\n");
    show_clients(f);
    fprintf(f, "\n--- Suspicious deposits ---\n");
    show_suspects(f);
    fprintf(f, "\n--- Environment ---\n");
    show_co2(f);
    fclose(f);
    return 1;
}
