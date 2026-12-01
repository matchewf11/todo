CFLAGS = -Wall -Wextra -Wpedantic -Werror
TARGET = todo
SRC = main.c
LDLIBS = -lsqlite3

.PHONY: clean all

all: $(TARGET)

clean:
	$(RM) .todo.db $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(LDLIBS) $(CFLAGS) -o $@ $(SRC)
