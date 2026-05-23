CC = gcc
CFLAGS = -Wall

all: city_manager monitor_reports

city_manager: main.c permissions.c district.c reports.c filter.c threshold.c
	$(CC) $(CFLAGS) $^ -o city_manager

monitor_reports: monitor_reports.c
	$(CC) $(CFLAGS) monitor_reports.c -o monitor_reports

clean:
	rm -f city_manager

