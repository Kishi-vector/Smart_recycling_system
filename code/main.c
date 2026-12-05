// Console version. Build: gcc main.c waste.c network.c -o recycling
// (the graphical version is gui.c, built on its own)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "recycling.h"

#define FILE_DEPOSITS "deposits.txt"
#define FILE_SENSORS  "sensors.txt"
#define FILE_CLIENTS  "clients.dat"
#define FILE_BINS     "bins.txt"
#define FILE_SUSPECTS "suspects.txt"
#define FILE_REPORT   "report.txt"

static waste queue;
static station *net;

/* reads one line, skipping blank ones (the decision tree may leave a newline in the input) */
static int read_line(const char *msg, char *line, int size) {
    do {
        printf("%s", msg);
        if (!fgets(line, size, stdin)) return 0;
    } while (!line[strspn(line, " \t\r\n")]);
    return 1;
}

static int read_int(const char *msg) {
    char line[50];
    return read_line(msg, line, sizeof(line)) ? atoi(line) : 0;
}

static void save_all(void) {
    save_clients(FILE_CLIENTS);
    save_bins(FILE_BINS);
    save_suspects(FILE_SUSPECTS);
    write_report(FILE_REPORT);
}

/* ================= CLIENT ================= */
static int by_points(const void *a, const void *b) {      /* sort client indexes, best first */
    double pa = clients[*(const int *)a].points, pb = clients[*(const int *)b].points;
    return (pb > pa) - (pb < pa);
}

static void leaderboard(int me) {
    int order[MAX_CLIENTS];
    for (int i = 0; i < nb_clients; i++) order[i] = i;
    qsort(order, nb_clients, sizeof(int), by_points);
    printf("--- Leaderboard (top 5) ---\n");
    for (int i = 0; i < nb_clients && i < 5; i++)
        printf("%d. #%d %-10s %6.1f pts%s\n", i + 1, clients[order[i]].id, clients[order[i]].name,
               clients[order[i]].points, order[i] == me ? "  <- you" : "");
    for (int i = 0; i < nb_clients; i++)
        if (order[i] == me) printf("Your rank: %d / %d\n", i + 1, nb_clients);
}

static void client_menu(int me) {
    Client *c = &clients[me];
    int choice;
    do {
        printf("\n=== %s (id %d) ===\n1. My stats\n2. CO2 saved\n3. Leaderboard\n4. Warnings\n5. Recent deposits\n0. Logout\n",
               c->name, c->id);
        choice = read_int("> ");
        switch (choice) {
        case 1: printf("Points: %.1f, deposits: %d\n", c->points, c->nb_trash); break;
        case 2: {
            double co2 = client_co2(c);
            printf("CO2 saved: %.1f kg = %.1f tree-years\n", co2, co2 / TREE_KG_CO2);
            break;
        }
        case 3: leaderboard(me); break;
        case 4: {
            int n = show_warnings(stdout, c->id);
            if (c->nb_trash >= MAX_DEPOSITS) { printf("Your deposit history is full.\n"); n++; }
            if (!n) printf("No warnings.\n");
            break;
        }
        case 5:
            for (int i = c->nb_trash - 1; i >= 0 && i >= c->nb_trash - 5; i--)
                printf("%s  %s  %.1f kg\n", c->Trash[i].date, c->Trash[i].type, c->Trash[i].weight_kg);
            if (!c->nb_trash) printf("No deposits yet.\n");
            break;
        }
    } while (choice != 0);
}

/* ================= CENTER SIDE (runs by itself at startup) ================= */
static int send_truck(void) {
    route r;
    if (!plan_route(net, &r)) { printf("No city bin is over %.0f%% full, no trip needed.\n", PICKUP_THRESHOLD * 100); return 0; }
    show_route(stdout, &r);
    for (int i = 1; i < r.n; i++)
        if (station_needs_pickup(r.nodes[i])) { printf("Station %d: ", r.nodes[i]); collect_at(r.nodes[i]); }
    return 1;
}
/* ================= ADMIN ================= */
static void admin_menu(void) {
    int choice;
    do {
        printf("\n=== ADMIN ===\n1. Bins\n2. Held deposits\n3. Approve deposit\n4. Reject deposit\n5. Stations\n6. Truck\n7. Clients\n0. Back\n");
        choice = read_int("> ");
        switch (choice) {
        case 1: show_bins(stdout); break;
        case 2: show_suspects(stdout); break;
        case 3: printf(approve_suspect(read_int("Deposit id: ")) ? "Approved.\n" : "Not found or bin full.\n"); break;
        case 4: printf(reject_suspect(read_int("Deposit id: ")) ? "Rejected.\n" : "Not found.\n"); break;
        case 5: show_stations(net, net); break;
        case 6: send_truck(); break;
        case 7: if (!nb_clients) printf("(none)\n"); else show_clients(stdout); break;
        }
    } while (choice != 0);
}

/* ================= MAIN ================= */
int main(void) {
    init_bins();
    init_waste(&queue);
    net = build_station_tree();
    printf("Minimum gateways: %d\n", min_Gateway(net));
    load_clients(FILE_CLIENTS);
    load_bins(FILE_BINS);
    load_suspects(FILE_SUSPECTS);

    /* the center's side, no menu: sensors, then the truck if a bin is full, then the trash it brought is sorted */
    read_sensors(FILE_SENSORS);
    if (send_truck()) {
        load_deposits(&queue, FILE_DEPOSITS);
        for (waste_element *e = queue.first; e; e = e->next) register_client(e->e.client_id);
        process_queue(&queue);
        process_bins();                           /* processing time: recycle the full bins */
    }

    int choice;
    do {
        printf("\n===== RECYCLING CENTER =====\n1. Client login\n2. Register\n3. Admin\n0. Quit\n");
        choice = read_int("> ");
        if (choice == 1 || choice == 2) {
            int id = read_int("Client id: ");
            int me = id <= 0 ? -1 : (choice == 2 ? register_client(id) : find_client(id));
            if (me < 0) printf(choice == 2 ? "Cannot register this id.\n" : "Unknown id, register first.\n");
            else client_menu(me);
        }
        else if (choice == 3) admin_menu();
    } while (choice != 0);

    save_all();
    free_waste(&queue);
    free_bins();
    free_suspects();
    free_stations(net);
    return 0;
}
