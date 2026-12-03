#include <stdio.h>
#include <string.h>
#include "recycling.h"

/* ================= MAIN ================= */
#ifndef GUI_BUILD
int main(void) {
    init_bins();

    station *net = build_station_tree();
    printf("Minimum gateways: %d\n", min_Gateway(net));

    waste queue;
    init_waste(&queue);
    printf("%d client(s) loaded from %s\n", load_clients(FILE_CLIENTS), FILE_CLIENTS);

    int choice;
    do {
        printf("\n===== MENU =====\n"
               " 1. Load deposits (%s)\n"
               " 2. Read sensors (%s)\n"
               " 3. Process the queue\n"
               " 4. Show clients\n"
               " 5. Show bins\n"
               " 6. Recycle (empty all bins)\n"
               " 7. Suspicious deposits\n"
               " 8. CO2 savings\n"
               " 9. Station network\n"
               "10. Mixed deposit (lowest common question)\n"
               "11. Save (%s + %s)\n"
               "12. Send the truck (shortest route to the full bins)\n"
               " 0. Quit\n> ", FILE_DEPOSITS, FILE_SENSORS, FILE_CLIENTS, FILE_REPORT);
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
        case 1: printf("%d deposit(s) queued.\n", load_deposits(&queue, FILE_DEPOSITS)); break;
        case 2: printf("%d bin(s) updated.\n", read_sensors(FILE_SENSORS)); break;
        case 3: process_queue(&queue); break;
        case 4: show_clients(stdout); break;
        case 5: show_bins(stdout); break;
        case 6: recycle_all(); break;
        case 7: show_suspects(stdout); break;
        case 8: show_co2(stdout); break;
        case 9: show_stations(net, net); break;
        case 10: {
            char t1[20], t2[20];
            printf("Two types (use _ for spaces): ");
            if (scanf("%19s %19s", t1, t2) != 2) break;
            for (char *p = t1; *p; p++) if (*p == '_') *p = ' ';
            for (char *p = t2; *p; p++) if (*p == '_') *p = ' ';
            Node *n = common_parent(t1, t2);
            if (!n) printf("Unknown type.\n");
            else if (n->question) printf("Lowest common question: %s\n", n->question);
            else printf("Same type: %s\n", n->category);
            break;
        }
        case 12: {
            route r;
            if (!plan_route(net, &r)) { printf("No bin is over 90%% full, no trip needed.\n"); break; }
            show_route(stdout, &r);
            for (int i = 1; i < r.n; i++)
                if (station_needs_pickup(r.nodes[i])) collect_at(r.nodes[i]);
            break;
        }
        case 11:
            if (save_clients(FILE_CLIENTS) && write_report(FILE_REPORT)) printf("Saved.\n");
            break;
        }
    } while (choice != 0);

    save_clients(FILE_CLIENTS);
    write_report(FILE_REPORT);
    free_suspects();
    free_stations(net);
    return 0;
}
#endif
