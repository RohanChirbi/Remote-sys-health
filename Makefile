CC = gcc
CFLAGS = -Wall -Wextra -O2 -I.

all: server agent

server: server.c metrics.o common.o cJSON.o
	$(CC) $(CFLAGS) server.c metrics.o common.o cJSON.o -o server -lm

agent: agent.c metrics.o common.o cJSON.o
	$(CC) $(CFLAGS) agent.c metrics.o common.o cJSON.o -o agent -lm

metrics.o: metrics.c metrics.h
	$(CC) $(CFLAGS) -c metrics.c

common.o: common.c common.h
	$(CC) $(CFLAGS) -c common.c

cJSON.o: cJSON.c cJSON.h
	$(CC) $(CFLAGS) -c cJSON.c

clean:
	rm -f server agent *.o *.log