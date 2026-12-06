# Smart Recycling System

A C simulation of a recycling center. Sensors report how full city bins are,
a truck collects the full ones, and the trash is sorted, scored, and reported.
Console version plus a GTK GUI.

## Run

    make gen        # generate test data (also deletes clients.dat)
    make run        # console version, type 0 to quit
    make run-gui    # GUI (needs GTK 3)

Quitting the console version writes data/report.txt.

## How it works

- Stations form a binary tree. Gateways are placed to cover all of them.
- The truck only goes into branches with a bin at 90% or more.
- Deposits go through a queue, then a decision tree picks the category.
- Each category has a stack with a capacity. At 90% it gets emptied.
- Clients are an array of structs, saved to clients.dat.
- Heavy or repeated deposits are held in a linked list for admin approval.

## Files

- code/main.c: console version
- code/gui_client.c: GTK version
- code/waste.c: queue, stacks, decision tree, clients, files
- code/network.c: station tree and truck route
- gen.c: makes the test data

## Known issues

- The GUI doesn't write report.txt.
- Rerunning without `make gen` can reject deposits as duplicates.
