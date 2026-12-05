CC = gcc
CFLAGS = -Wall -Wextra -I.
SRC = code/main.c code/waste.c code/network.c

all: recycling

recycling: $(SRC) recycling.h
	$(CC) $(CFLAGS) $(SRC) -o recycling

gui_client: code/gui_client.c code/waste.c code/network.c recycling.h
	$(CC) $(CFLAGS) code/gui_client.c -o gui_client $$(pkg-config --cflags --libs gtk+-3.0) -lm

genbin: gen.c
	$(CC) $(CFLAGS) gen.c -o gen

gen: genbin
	rm -f data/clients.dat
	cd data && ../gen

run: recycling
	cd data && ../recycling

run-gui: gui_client
	cd data && ../gui_client

demo: recycling genbin
	cd data && ../gen 20 && ../recycling

clean:
	rm -f recycling gui_client gen

.PHONY: all run run-gui demo clean update this gen genbin
