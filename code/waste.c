#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "recycling.h"

int (*ask_hook)(const char *, const char *) = NULL;
//comments here are in english//
//our decision tree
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

static Node thick = {"Thick?", &cardboard, &paper, NULL, 0};
static Node greasy = {"Greasy?", &general, &thick, NULL, 0};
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

int search(const char *k, Node *root) {           //locates a category in our tree and fetches the points
    if (root == NULL) return 0;
    if (root->category && !strcmp(root->category, k)) return root->points;
    int r = search(k, root->yes);
    if (r) return r;
    return search(k, root->no);
}

Node *find_leaf(Node *root, const char *cat) {   //locates a category in our tree
    if (!root) return NULL;
    if (root->category && !strcmp(root->category, cat)) return root;
    Node *l = find_leaf(root->yes, cat);
    return l ? l : find_leaf(root->no, cat);
}

Node *lca(Node *root, Node *p, Node *q) {         //finds the common parent of two nodes(used for a complex object)
    if (!root || root == p || root == q) return root;
    Node *l = lca(root->yes, p, q);
    Node *r = lca(root->no, p, q);
    if (l && r) return root;
    return l ? l : r;
}

Node *common_parent(const char *t1, const char *t2) {   //complex object
    Node *p = find_leaf(&decision_root, t1);
    Node *q = find_leaf(&decision_root, t2);
    return (p && q) ? lca(&decision_root, p, q) : NULL;
}

#define MAX_ANSWERS 5000

typedef struct {
    char item[50];
    char question[50];
    int answer;
} SavedAnswer;

static SavedAnswer answers[MAX_ANSWERS];
static int answer_count = 0;
static int answers_loaded = 0;

void load_answers(void) { //readds our answers.txt into the answers array
    if (answers_loaded) return;
    answers_loaded = 1;

    FILE *f = fopen("answers.txt", "r");
    if (!f) {
        printf("[WARNING] answers.txt not found.\n");
        return;
    }

    char item[50], question[50], answer[8];

    while (answer_count < MAX_ANSWERS &&
           fscanf(f, "%49s %49s %7s", item, question, answer) == 3) {

        if (strcmp(answer, "y") && strcmp(answer, "Y") &&
            strcmp(answer, "n") && strcmp(answer, "N")) {
            printf("[WARNING] Invalid answer for %s: %s\n", item, question);
            continue;
        }

        for (char *p = item; *p; p++)
            if (*p == '_') *p = ' ';

        strcpy(answers[answer_count].item, item);
        strcpy(answers[answer_count].question, question);
        answers[answer_count].answer = (answer[0] == 'y' || answer[0] == 'Y');
        answer_count++;
    }

    fclose(f);
    printf("[INFO] Loaded %d answers.\n", answer_count);
}

int lookup_answer(const char *q, const char *item) { //finds the saved answer for that item
    load_answers();
    for (int i = 0; i < answer_count; i++)
        if (!strcmp(answers[i].item, item) && !strcmp(answers[i].question, q))
            return answers[i].answer;
    return -1;
}

int ask(const char *q, const char *item) { //1 is yes, 0 is no
    if (ask_hook) return ask_hook(q, item);

    int r = lookup_answer(q, item);
    if (r != -1) return r;

    printf("[WARNING] Missing answer for: %s - %s\n", item, q);

    char c;
    do {
        printf("%s: %s (y/n): ", item, q);
        if (scanf(" %c", &c) != 1) return 0;
    } while (c != 'y' && c != 'Y' && c != 'n' && c != 'N');

    return c == 'y' || c == 'Y';
}

Node *classify(const char *item) { //uses the functions above to classify our item(pops a question if said item is nto registered in our databse)
    Node *leaf = find_leaf(&decision_root, item);
    if (leaf) return leaf;
    Node *n = &decision_root;
    char t1[20], t2[20];
    int complex = 0;
    if (lookup_answer("Complex?", item) == 1 && sscanf(item, "%19s %19s", t1, t2) == 2) {
        Node *p = common_parent(t1, t2);
        if (p) { n = p; complex = 1; }
    }
    while (n->question)
        n = (complex || ask(n->question, item)) ? n->yes : n->no;
    return n;
}
void init_waste(waste *w) { //initializes a waste queue
    w->first = NULL;
    w->last = NULL;
    w->nb_values = 0;
}

bool is_emptywaste(waste *w) { //checks if our queue is empty (true=empty)
    return w->nb_values == 0;
}
//deposits read from deposits.txt which is the trash we got from our trucks
void enqueue(waste *w, Deposit d) { //adds a deposit into our queue (last)
    waste_element *k = malloc(sizeof(waste_element));
    if (!k) return;
    k->e = d;
    k->next = NULL;
    if (!w->first) w->first = k;
    else w->last->next = k;
    w->last = k;
    w->nb_values++;
}

Deposit dequeue(waste *w) { //removes a deposit out of our queue (first)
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

void free_waste(waste *w) {
    while (!is_emptywaste(w)) dequeue(w);
}

//bins of each category(after classification)
bin bins[NB_BINS];
double processed_kg[NB_BINS];                     //our post-classification kg of each bin
double city_kg[NB_NODES];                         // the city bin

static void init_bin(bin *b, const char *name, double capacity) {
    strncpy(b->name, name, sizeof(b->name) - 1);
    b->name[sizeof(b->name) - 1] = '\0';
    b->first = NULL;
    b->current_kg = 0;
    b->nb_value = 0;
    b->capacity_kg = capacity;
}

void init_bins(void) { //our classification bins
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

bin *find_bin(const char *name) { //find a specific bin in our array
    for (int i = 0; i < NB_BINS; i++)
        if (!strcmp(bins[i].name, name)) return &bins[i];
    return NULL;
}

bool push(bin *b, int id, float kg) { //adds a classified element to its corresponding bin(adds on top)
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

float pop(bin *b) {         //removes the top element and returns its weight                 
    if (!b->first) return 0;
    bin_element *e = b->first;
    float kg = e->weight_kg;
    b->first = e->next;
    b->current_kg -= kg;
    b->nb_value--;
    free(e);
    return kg;
}

float empty_bin(bin *b) { //empties our classified bin into each corresponding processing procedure(different for each element)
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

void recycle_all(void) { //a major processing enforcer(on every single bin)
    for (int i = 0; i < NB_BINS; i++)
        if (bins[i].first || bins[i].current_kg > 0) empty_bin(&bins[i]);
}

int process_bins(void) { //bins that need processing go through it and are emptied
    int n = 0;
    for (int i = 0; i < NB_BINS; i++)
        if (bins[i].current_kg >= 0.9 * bins[i].capacity_kg) {
            empty_bin(&bins[i]);
            n++;
        }
    return n;
}

void free_bins(void) { //frees the bins (memory cleanup)
    for (int i = 0; i < NB_BINS; i++)
        while (bins[i].first) pop(&bins[i]);
}

void show_bins(FILE *out) { //prints status of all of our post-classified bins ready for processing
    for (int i = 0; i < NB_BINS; i++)
        fprintf(out, "%-14s %7.2f / %7.2f kg (%5.1f%%), %u item(s)\n",
                bins[i].name, bins[i].current_kg, bins[i].capacity_kg,
                100.0 * bins[i].current_kg / bins[i].capacity_kg, bins[i].nb_value);
}
//clients
Client clients[MAX_CLIENTS];
int nb_clients = 0;

int find_client(int id) {      //given the id of a client, returns his index in the list
    for (int i = 0; i < nb_clients; i++)
        if (clients[i].id == id) return i;
    return -1;
}

int create_client(int id) {   //creates a new client
    if (nb_clients >= MAX_CLIENTS) return -1;
    Client *c = &clients[nb_clients];
    memset(c, 0, sizeof(Client));
    c->id = id;
    sprintf(c->name, "Client%d", id);
    return nb_clients++;
}

int register_client(int id) {       //registers a new client
    int i = find_client(id);
    return i >= 0 ? i : create_client(id);
}

void show_clients(FILE *out) { //prints all clients
    for (int i = 0; i < nb_clients; i++)
        fprintf(out, "#%d %-10s %6.1f pts, %d deposit(s)\n",
                clients[i].id, clients[i].name, clients[i].points, clients[i].nb_trash);
}

//questionable deposits
static suspect *sus_log = NULL; //chained list of questionable deposits and their reasons 

static int is_suspect_id(int id) { //checks if a  deposit's id is in the suspect list
    for (suspect *s = sus_log; s; s = s->next)
        if (s->d.id == id) return 1;
    return 0;
}

void add_suspect(Deposit d, const char *reason) { //adds an deposit to the suspect list
    suspect *s = malloc(sizeof(suspect));
    if (!s) return;
    s->d = d;
    strncpy(s->reason, reason, sizeof(s->reason) - 1);
    s->reason[sizeof(s->reason) - 1] = '\0';
    s->next = sus_log;
    sus_log = s;
}

const char *check_suspicious(Client *c, Deposit d) { //checks if a deposit is sus and adds teh reason
    if (d.weight_kg >= SUS_WEIGHT_KG) return "very heavy deposit";
    int n = c->nb_trash;
    if (n >= 2 &&
        !strcmp(c->Trash[n-1].type, d.type) && c->Trash[n-1].weight_kg == d.weight_kg &&
        !strcmp(c->Trash[n-2].type, d.type) && c->Trash[n-2].weight_kg == d.weight_kg)
        return "repeated identical deposits";
    return NULL;
}

void show_suspects(FILE *out) { //prints out the sus deposits along with their client and content
    if (!sus_log) { fprintf(out, "(none)\n"); return; }
    for (suspect *s = sus_log; s; s = s->next)
        fprintf(out, "deposit #%d, client %d, %s %.1f kg: %s\n",
                s->d.id, s->d.client_id, s->d.type, s->d.weight_kg, s->reason);
}

void free_suspects(void) { //empties the chained list (memory clean up)
    while (sus_log) {
        suspect *t = sus_log;
        sus_log = sus_log->next;
        free(t);
    }
}

int approve_suspect(int id) { //a held sus deposit got approved
    suspect **pp = &sus_log;
    while (*pp && (*pp)->d.id != id) pp = &(*pp)->next;
    if (!*pp) return 0;
    suspect *s = *pp;
    Deposit d = s->d;
    bin *b = find_bin(d.type);
    if (!b || !push(b, d.id, (float)d.weight_kg)) return 0;
    processed_kg[b - bins] += d.weight_kg;
    int idx = find_client(d.client_id);
    if (idx >= 0) {
        Client *c = &clients[idx];
        c->points += search(d.type, &decision_root);
        if (c->nb_trash < MAX_DEPOSITS) c->Trash[c->nb_trash++] = d;
    }
    *pp = s->next;
    free(s);
    return 1;
}

int reject_suspect(int id) { //a held sus deposit is rejected
    suspect **pp = &sus_log;
    while (*pp && (*pp)->d.id != id) pp = &(*pp)->next;
    if (!*pp) return 0;
    suspect *s = *pp;
    *pp = s->next;
    free(s);
    return 1;
}

//how much CO2 is saved by each kg?
static const double co2_per_kg[NB_BINS] = {
    1.5,  /* Plastic */   0.3,  /* Glass */         1.0,  /* Paper */
    0.9,  /* Cardboard */ 4.0,  /* Metal */         2.0,  /* E-waste */
    3.0,  /* Textile */   0.05, /* Construction */  0.1,  /* Garden */
    0.5,  /* Food waste */0.0,  /* General waste */ 0.0,  /* Chemical */
    0.0,  /* Biomedical */0.0   /* Radioactive */
};

void show_co2(FILE *out) {  //prints the center's total CO2 saved
    double total = 0;
    for (int i = 0; i < NB_BINS; i++) total += processed_kg[i] * co2_per_kg[i];
    fprintf(out, "CO2 saved: %.1f kg = %.1f tree-years\n", total, total / TREE_KG_CO2);
}
double client_co2(Client *c) {   //calculates the amount of CO2 saved by a client
    double total = 0;
    for (int i = 0; i < c->nb_trash; i++) {
        bin *b = find_bin(c->Trash[i].type);
        if (b) total += c->Trash[i].weight_kg * co2_per_kg[b - bins];
    }
    return total;
}

int show_warnings(FILE *out, int client_id) {    //prints warning for questionable deposits
    int n = 0;
    for (suspect *s = sus_log; s; s = s->next)
        if (s->d.client_id == client_id) {
            fprintf(out, "Deposit #%d (%s, %.1f kg) is on hold: %s\n", s->d.id, s->d.type, s->d.weight_kg, s->reason);
            n++;
        }
    return n;
}

void judge_deposit(Deposit d) { //validates and classifies a deposit (not sus or invalid)
    if (d.weight_kg <= 0) {
        printf("[REJECTED] deposit %d has an invalid weight\n", d.id);
        return;
    }

    int idx = find_client(d.client_id);
    if (idx < 0) { printf("[REJECTED] unknown client %d\n", d.client_id); return; }
    Client *c = &clients[idx];

    if (is_suspect_id(d.id)) { printf("[REJECTED] duplicate %d\n", d.id); return; }
    for (int i = 0; i < c->nb_trash; i++)
        if (c->Trash[i].id == d.id) { printf("[REJECTED] duplicate %d\n", d.id); return; }

    Node *leaf = classify(d.type);
    strncpy(d.type, leaf->category, sizeof(d.type) - 1);
    d.type[sizeof(d.type) - 1] = '\0';

   //sus, gets put on hold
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

void process_queue(waste *w) { //only valid gets classified
    int n = 0;
    while (!is_emptywaste(w)) {
        judge_deposit(dequeue(w));
        n++;
    }
    printf("%d deposit(s) processed.\n", n);
}

//les fichiers
//deposits.txt
int load_deposits(waste *w, const char *file) { //reads our deposits.txt file and makes the way for enqueue
    FILE *f = fopen(file, "r");
    if (!f) { printf("Cannot open %s\n", file); return 0; }
    char line[200];
    int n = 0, ln = 0;
    while (fgets(line, sizeof(line), f)) {
        ln++;
        Deposit d;
        memset(&d, 0, sizeof(d));
        if (sscanf(line, "%d %19s %lf %10s %d",
                   &d.id, d.type, &d.weight_kg, d.date, &d.client_id) != 5
            || d.client_id <= 0 || d.weight_kg <= 0) {
            if (line[strspn(line, " \t\r\n")])    /* ignore blank lines silently */
                printf("[WARNING] %s line %d invalid, skipped\n", file, ln);
            continue;
        }
        for (char *p = d.type; *p; p++) if (*p == '_') *p = ' ';
        enqueue(w, d);
        n++;
    }
    fclose(f);
    return n;
}
//sensors.txt
int read_sensors(const char *file) { //reads and fills city_kg, which we use to track teh necessity of a truck dispatch
    FILE *f = fopen(file, "r");
    if (!f) { printf("Cannot open %s\n", file); return 0; }
    int id, n = 0;
    double kg;
    while (fscanf(f, "%d %lf", &id, &kg) == 2) {
        if (id < 1 || id >= NB_NODES || kg < 0) continue;
        city_kg[id] = kg;
        n++;
        if (kg >= PICKUP_THRESHOLD * CITY_BIN_CAPACITY)
            printf("[SENSOR ALERT] city bin at station %d is over %.0f%% full (%.1f / %d kg)\n",
                   id, PICKUP_THRESHOLD * 100, kg, CITY_BIN_CAPACITY);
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
/////saving and loading clients between runs so no data is lost
int load_clients(const char *file) {
    FILE *f = fopen(file, "rb");
    if (!f) return 0;                             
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

static void write_stack(FILE *f, bin_element *e, int i) {  //saves a bin content to bins.txt
    if (!e) return;
    write_stack(f, e->next, i);
    fprintf(f, "%d %d %f\n", i, e->id, e->weight_kg);
}

int save_bins(const char *file) { //
    FILE *f = fopen(file, "w");
    if (!f) { printf("Cannot write %s\n", file); return 0; }
    for (int i = 0; i < NB_BINS; i++)
        write_stack(f, bins[i].first, i);
    fclose(f);
    return 1;
}
//same as what we did for clients, saving progress between runs
int load_bins(const char *file) {
    FILE *f = fopen(file, "r");
    if (!f) return 0;
    int i, id, n = 0;
    float kg;
    while (fscanf(f, "%d %d %f", &i, &id, &kg) == 3)
        if (i >= 0 && i < NB_BINS && push(&bins[i], id, kg)) n++;
    fclose(f);
    return n;
}

static void write_suspects(FILE *f, suspect *s) { //saves suspects to suspects.txt
    if (!s) return;
    write_suspects(f, s->next);
    char t[sizeof(s->d.type)];
    strcpy(t, s->d.type);
    for (char *p = t; *p; p++) if (*p == ' ') *p = '_';
    fprintf(f, "%d %s %.2f %s %d\n%s\n", s->d.id, t, s->d.weight_kg, s->d.date, s->d.client_id, s->reason);
}

int save_suspects(const char *file) {
    FILE *f = fopen(file, "w");
    if (!f) { printf("Cannot write %s\n", file); return 0; }
    write_suspects(f, sus_log);
    fclose(f);
    return 1;
}
//same as the two before
int load_suspects(const char *file) {
    FILE *f = fopen(file, "r");
    if (!f) return 0;
    Deposit d;
    char reason[200];
    int n = 0;
    memset(&d, 0, sizeof(d));
    while (fscanf(f, "%d %19s %lf %10s %d ", &d.id, d.type, &d.weight_kg, d.date, &d.client_id) == 5
           && fgets(reason, sizeof(reason), f)) {
        reason[strcspn(reason, "\n")] = '\0';
        for (char *p = d.type; *p; p++) if (*p == '_') *p = ' ';
        add_suspect(d, reason);
        register_client(d.client_id);
        n++;
    }
    fclose(f);
    return n;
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
