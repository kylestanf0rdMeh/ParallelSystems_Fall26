CXX = mpic++
OPTS = -O3 -std=c++11 -Wall -I./src

SRCS = src/argparse.cpp src/io.cpp src/quadtree.cpp src/main.cpp

EXEC = nbody

all: clean compile

compile:
	$(CXX) $(SRCS) $(OPTS) -o $(EXEC)

clean:
	rm -f $(EXEC)
