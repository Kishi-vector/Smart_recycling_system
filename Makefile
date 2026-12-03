CC = gcc
CFLAGS = -Wall -Wextra -I.
SRC = code/main.c code/waste.c code/network.c

all: recycling

recycling: $(SRC) recycling.h
	$(CC) $(CFLAGS) $(SRC) -o recycling

gui_client: code/gui_client.c code/waste.c code/network.c recycling.h
	$(CC) $(CFLAGS) code/gui_client.c -o gui_client $$(pkg-config --cflags --libs gtk+-3.0) -lm

run: recycling
	cd data && ../recycling

run-gui: gui_client
	cd data && ../gui_client

clean:
	rm -f recycling gui_client

.PHONY: all run run-gui clean
