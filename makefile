# CC and CFLAGS are varilables
CC = g++
CFLAGS = -c $(OPTFLAGS)
OPTFLAGS = -O2
DBGFLAGS = -g -D_DEBUG_ON_

all: bin/router

bin:
	mkdir -p bin

bin/router: main.o graph.o grid.o parser.o router.o | bin
	$(CC) -o $@ $^ $(OPTFLAGS)

main.o: src/main.cpp src/graph.h src/grid.h src/parser.h src/router.h
	$(CC) $(CFLAGS) $< -o $@

graph.o: src/graph.cpp src/graph.h
	$(CC) $(CFLAGS) $< -o $@

grid.o: src/grid.cpp src/grid.h
	$(CC) $(CFLAGS) $< -o $@

parser.o: src/parser.cpp src/parser.h
	$(CC) $(CFLAGS) $< -o $@

router.o: src/router.cpp src/router.h
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f *.o bin/router


