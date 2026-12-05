# Recycling Center

Smart recycling center in C: decision tree, deposit queue, LIFO bins, clients and points, suspicious deposits, CO2, station network with gateways, truck route.

## Layout

- `recycling.h`: constants, structs, prototypes
- `code/waste.c`: tree, queue, bins, clients, suspects, CO2, files
- `code/network.c`: station binary tree, truck route
- `code/main.c`: console menu (center + client)
- `code/gui_client.c`: GTK3 client interface
- `data/`: input and saved files (run everything from here)

## Build

    make               # builds ./recycling
    make run
    make gui_client    # needs GTK3
    make run-gui
    make clean

Run the console version first. It saves `bins.txt`, `suspects.txt` and `clients.dat`, which the GUI only reads.

## Input files

One record per line, space-separated, `.` for decimals. Blank lines are ignored; invalid lines are skipped with a warning.

**deposits.txt**: `id type weight_kg date client_id`

    1 Plastic 2.5 2026-12-01 101
    3 Cardboard_box 0.6 2026-12-02 102

`id` is a unique positive integer (duplicates are rejected). `type` is up to 19 characters, with `_` for spaces. `date` is `YYYY-MM-DD`.

**sensors.txt**: bin name (spaces allowed), then kg

    Glass 92.5
    Food waste 40

Valid names: Plastic, Glass, Paper, Cardboard, Metal, E-waste, Textile, Construction, Garden, Food waste, General waste, Chemical, Biomedical, Radioactive. Unknown names are ignored.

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

`bins.txt`, `suspects.txt`, `clients.dat`, `report.txt` (written on quit). Don't edit them. Delete `clients.dat` if you change `Client` or `MAX_DEPOSITS`.

- `bins.txt`: `bin_index deposit_id kg`, oldest first
- `suspects.txt`: two lines per deposit, the deposit then the reason
- `clients.dat`: binary. Delete it if you change the `Client` struct or `MAX_DEPOSITS`.
- `report.txt`: summary written on quit
