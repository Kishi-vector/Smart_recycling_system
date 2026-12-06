# Smart Recycling System

A C simulation of a recycling center. Sensors report how full city bins are,
a truck collects the full ones, and the trash is sorted, scored, and reported.
Admin console version for monitoring+a gui for clients

## How to run

    make gen        # generates our data
    make run        # the admin console
    make run-gui    # the client gui

For a detailed report: cat data/report.txt (after quitting the admin console)

## How it works

- Stations form a binary tree. Gateways are placed to cover all of them by repeating the messages of the sensors in each station.
- Once a station's bin reaches 90%, the truck is alerted and has to collect it.
- Deposits are delivered to our center through deposits.txt where they go through a queue, then a decision tree picks the category.
- Each category has a stack with a capacity. At 90% it gets emptied for processing reasons that are fit for each type
- Clients are an array of structs, saved to clients.dat.
- Heavy or repeated deposits are held in a linked list for admin approval.
- Further calculations reveal the points and rank of each client depending on his contributions.

## Files

- code/main.c: console version
- code/gui_client.c: GTK version
- code/waste.c: queue, stacks, decision tree, clients, files
- code/network.c: station tree and truck route
- gen.c: makes the test data

