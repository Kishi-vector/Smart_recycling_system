CC     = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude
TARGET = recycling

all: $(TARGET)

$(TARGET): src/main.c src/waste.c src/network.c include/recycling.h
	$(CC) $(CFLAGS) src/main.c src/waste.c src/network.c -o $@

clean:
	rm -f $(TARGET)

.PHONY: all clean
