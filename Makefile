CC = gcc
CFLAGS = -Wall -Wextra -I.
SRC = code/main.c code/waste.c code/network.c

all: recycling

recycling: $(SRC) recycling.h
	$(CC) $(CFLAGS) $(SRC) -o recycling

gui_client: code/gui_client.c code/waste.c code/network.c recycling.h
	$(CC) $(CFLAGS) code/gui_client.c -o gui_client $$(pkg-config --cflags --libs gtk+-3.0) -lm

gen: gen.c
	$(CC) $(CFLAGS) gen.c -o gen

run: recycling
	cd data && ../recycling

run-gui: gui_client
	cd data && ../gui_client

demo: recycling gen
	cd data && ../gen 20 && ../recycling

clean:
	rm -f recycling gui_client gen

.PHONY: all run run-gui demo clean
