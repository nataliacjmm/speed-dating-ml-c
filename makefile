CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra
LDLIBS = -lm

all: precision interactivo

precision: precision.o knn.o
	$(CC) $^ -o $@ $(LDLIBS)

interactivo: interactivo.o knn.o
	$(CC) $^ -o $@ $(LDLIBS)

%.o: %.c knn.h
	$(CC) $(CFLAGS) -c $< -o $@

run: precision
	./precision

clean:
	rm -f *.o precision interactivo precision.exe interactivo.exe

.PHONY: all run clean
