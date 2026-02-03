CXX=g++
CXXFLAGS=-std=c++17 -O2

SRC=src/main.cpp src/Wordle.cpp src/Statistics.cpp
OUT=wordle

run: $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT)
	./$(OUT)

clean:
	rm -f $(OUT)
