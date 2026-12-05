# Recycling Center

Smart recycling center in C. Sensors flag full city bins, a truck collects the unsorted trash along the shortest route through a binary tree of stations, and the center sorts it with a decision tree into category bins. Clients earn points and CO2 savings, and suspicious deposits are held for review.

## How it works

1. Sensors report the kg in each station's city bin.
2. When a bin is at 90% of 800 kg, the truck goes out. It visits only the branches with a full bin and empties them. Gateways are placed so every station is covered.
3. The trash it brings enters a queue at the center (first in, first out).
4. A decision tree of yes/no questions sorts each deposit into one of 14 categories.
5. Suspicious deposits (very heavy, or the same deposit repeated) are held for an admin to approve or reject.
6. The rest go onto the stack of their category bin (last in, first out), and the client gets points and CO2 savings.
7. Category bins at 90% or more are emptied (recycled).

Data structures: binary trees (decision tree, station network, truck route), queue (deposits), stacks (category bins), linked list (held deposits), arrays (clients and their history, city bins, lookup tables).

## Layout

- `recycling.h`: constants, structs, prototypes
- `code/waste.c`: decision tree, queue, bins, clients, suspects, CO2, files
- `code/network.c`: station binary tree, truck route
- `code/main.c`: console menu (client and admin)
- `code/gui_client.c`: GTK3 interface
- `gen.c`: optional test-data generator
- `data/`: input and saved files (run everything from here)

## Build and run

    make               # builds ./recycling
    make run
    make gui_client    # needs GTK3
    make run-gui
    make gen           # builds the test-data generator
    make demo          # generates fresh data, then runs the center
    make clean

Run the console version first. At startup it reads the sensors, sends the truck if a bin is full, sorts what the truck brought, then opens the menu. On quit it saves `bins.txt`, `suspects.txt`, `clients.dat` and `report.txt`.

The GUI loads those saved files and the sensors, draws the station tree with its gateways, and animates the truck. When the truck finishes, it sorts the deposits. It saves on close.

`make demo` overwrites `deposits.txt`, `sensors.txt` and `answers.txt` in `data/`. Restore them with `git checkout data/`.

Settings are in `recycling.h`: `CITY_BIN_CAPACITY` (800 kg), `PICKUP_THRESHOLD` (0.9) and `SUS_WEIGHT_KG` (200 kg).

## Input files

One record per line, space-separated, `.` for decimals. Blank lines are ignored.

**deposits.txt**: `id type weight_kg date client_id`

    1 Plastic 2.5 2026-12-01 101
    3 Cardboard_box 0.6 2026-12-02 102

`id` is a unique positive integer (duplicates are rejected). `type` is up to 19 characters, with `_` for spaces. `date` is `YYYY-MM-DD`. Invalid lines are skipped with a warning. These are the trash the truck brings, so they are only loaded when a truck goes out.

**sensors.txt**: `station_id kg`

    1 320.0
    8 750.5

Stations are 1 to 11 (0 is the depot). A truck goes out only if a station has 720 kg or more (90% of 800). Station ids outside 1 to 11 are ignored, and a malformed line stops the reading.

**answers.txt**: `item question y|n`

    Cardboard_box Paper-like? y

`item` must match the deposit `type`. `question` is the tree text, without spaces. Category names (`Plastic`, `Glass`...) need no answers. Any other type needs one answer per question on its path, otherwise the program asks in the terminal.

| Result | Answers (in order) |
|---|---|
| E-waste | Hazardous? n, Electronic? y |
| Metal | ..., Electronic? n, Metal? y |
| Glass | ..., Metal? n, Glass? y |
| Plastic | ..., Glass? n, Plastic? y |
| Textile | ..., Plastic? n, Cloth? y |
| Construction | ..., Cloth? n, Construction? y |
| Garden | ..., Construction? n, Food/plant? y, Garden? y |
| Food waste | ..., Food/plant? y, Garden? n |
| General waste | ..., Food/plant? n, Paper-like? n |
| General waste (greasy) | ..., Paper-like? y, Greasy? y |
| Cardboard | ..., Paper-like? y, Greasy? n, Thick? y |
| Paper | ..., Paper-like? y, Greasy? n, Thick? n |
| Radioactive | Hazardous? y, Radioactive? y |
| Biomedical | Hazardous? y, Radioactive? n, Medical? y |
| Chemical | Hazardous? y, Radioactive? n, Medical? n |

`...` = every earlier answer on the path is `n`.

## Generated files

Don't edit these.

- `bins.txt`: `bin_index deposit_id kg`, oldest first
- `suspects.txt`: two lines per deposit, the deposit then the reason
- `clients.dat`: binary. Delete it if you change the `Client` struct or `MAX_DEPOSITS`.
- `report.txt`: summary written on quit
