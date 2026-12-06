// makes the test files (deposits, sensors, bins, suspects, answers) in the current folder
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// the 12 categories, then 3 items that go through the tree
static const char *TYPES[] = {"Plastic", "Glass", "Paper", "Cardboard", "Metal", "E-waste",
    "Textile", "Construction", "Garden", "Chemical", "Biomedical", "Radioactive",
    "Cardboard_box", "Pizza_box", "Banana_peel"};

// complex items, two categories in one object (they use the common parent)
static const char *COMPLEX[] = {"Glass_Metal", "Plastic_Glass", "Metal_E-waste", "Textile_Plastic"};

static const char *NO[] = {"Hazardous?", "Electronic?", "Metal?", "Glass?",
    "Plastic?", "Cloth?", "Construction?", "Food/plant?"};

static const int CAP[] = {500, 500, 400, 400, 600, 300, 300, 1000, 800, 800, 1000, 200, 100, 50};
static const char *SUS_TYPES[] = {"Metal", "Construction", "Garden", "Plastic", "Glass"};

static double rnd(double a, double b) { return a + (b - a) * rand() / RAND_MAX; }

// bad deposits, so the admin panel and the warnings have something to show
static void bad_deposits(FILE *f, int id) {
    fprintf(f, "%d Metal 250.0 2026-12-05 101\n", id);          // held: very heavy
    fprintf(f, "%d Glass 3.0 2026-12-05 101\n", id + 1);
    fprintf(f, "%d Glass 3.0 2026-12-05 101\n", id + 1);        // rejected: duplicate id
    fprintf(f, "%d Radioactive 40.0 2026-12-05 101\n", id + 2);
    fprintf(f, "%d Radioactive 40.0 2026-12-05 102\n", id + 3); // rejected: bin full (50 kg)
    fprintf(f, "%d Plastic -2.0 2026-12-05 101\n", id + 4);      // skipped: invalid weight
}

int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 20, i, j, hot;
    FILE *f;
    srand((unsigned)time(NULL));//random generator so each run is different

    f = fopen("deposits.txt", "w");
    for (i = 1; i <= n; i++) {
        // 1 in 5 is a complex item
        const char *t = rand() % 5 == 0 ? COMPLEX[rand() % 4] : TYPES[rand() % 15];//approxmately one in 5 items is complex
        fprintf(f, "%d %s %.1f 2026-12-%02d %d\n", i, t,
                rnd(0.1, 10), 1 + rand() % 5, 101 + rand() % 10);
    }
    bad_deposits(f, n + 1);
    fclose(f);

    // sensors.txt: station id and kg, one bin is always almost full so the truck leaves
    f = fopen("sensors.txt", "w");
    hot = 1 + rand() % 11;//"hot" bin is always almost full so we have a reason to leave
    for (i = 1; i <= 11; i++)
        fprintf(f, "%d %.1f\n", i, i == hot ? rnd(730, 790) : rnd(50, 700));
    fclose(f);

    f = fopen("bins.txt", "w");
    hot = rand() % 14;
    for (i = 0; i < 14; i++) {
        double fill = CAP[i] * (i == hot ? rnd(0.9, 0.97) : rnd(0.1, 0.6));//hot bin always full
        for (j = 0; j < 3; j++)
            fprintf(f, "%d %d %.1f\n", i, 5000 + i * 3 + j, fill / 3);
    }
    fclose(f);

    f = fopen("suspects.txt", "w");
    for (i = 0; i < 3; i++)
        fprintf(f, "%d %s %.1f 2026-12-%02d %d\n%s\n", 9001 + i, SUS_TYPES[rand() % 5],//writes sus deposits 
                rnd(200, 400), 1 + rand() % 5, 101 + rand() % 10, "very heavy deposit");
    fclose(f);

    f = fopen("answers.txt", "w");//some examples
    for (j = 0; j < 8; j++) fprintf(f, "Cardboard_box %s n\n", NO[j]);
    fprintf(f, "Cardboard_box Paper-like? y\nCardboard_box Greasy? n\nCardboard_box Thick? y\n");
    for (j = 0; j < 8; j++) fprintf(f, "Pizza_box %s n\n", NO[j]);
    fprintf(f, "Pizza_box Paper-like? y\nPizza_box Greasy? y\n");
    for (j = 0; j < 7; j++) fprintf(f, "Banana_peel %s n\n", NO[j]);
    fprintf(f, "Banana_peel Food/plant? y\nBanana_peel Garden? n\n");
    for (j = 0; j < 4; j++) fprintf(f, "%s Complex? y\n", COMPLEX[j]);
    fclose(f);
    return 0;
}
