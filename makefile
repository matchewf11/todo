CFLAGS = -Wall -Wextra -Wpedantic -Werror
TARGET = todo
SRC = main.c
FLAGS = -lsqlite3

$(TARGET): $(SRC)
	$(CC) $(FLAGS) $(CFLAGS) -o $@ $^
