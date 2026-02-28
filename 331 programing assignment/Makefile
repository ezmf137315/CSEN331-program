CC      = gcc
CFLAGS  = -Wall -Wextra -g
TARGETS = ap client

all: $(TARGETS)

ap: ap.c common.h checksum.h
	$(CC) $(CFLAGS) -o ap ap.c

client: client.c common.h checksum.h
	$(CC) $(CFLAGS) -o client client.c

clean:
	rm -f $(TARGETS)

.PHONY: all clean
