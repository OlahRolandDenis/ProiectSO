CC = gcc
CFLAGS = -Wall

all: city_manager

city_manager: main.c
	$(CC) $(CFLAGS) main.c -o city_manager

clean:
	rm -f city_manager