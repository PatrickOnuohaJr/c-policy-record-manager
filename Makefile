CC=gcc
CFLAGS=-Wall -Wextra -O2 -std=c11

all: policy_manager

policy_manager: main.c
	$(CC) $(CFLAGS) main.c -o policy_manager

clean:
	rm -f policy_manager