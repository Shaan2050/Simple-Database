CC      ?= gcc
CFLAGS  ?= -std=c11 -g -O0 -Wall -Wextra 
TARGET  := bplus_db.exe
OBJS    := main.o btree.o
HDRS    := btree.h

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

main.o: main.c $(HDRS)
	$(CC) $(CFLAGS) -c main.c

btree.o: btree.c $(HDRS)
	$(CC) $(CFLAGS) -c btree.c

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) *.o

.PHONY: all run clean