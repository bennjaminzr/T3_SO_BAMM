CXX      = g++
CXXFLAGS = -Wall -Wextra -std=c++17
LDLIBS   = -lpthread
SRC      = $(wildcard *.cpp)
OBJ      = $(SRC:.cpp=.o)
HDR      = $(wildcard *.hpp)

simulador: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ) $(LDLIBS)

%.o: %.cpp $(HDR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) simulador

.PHONY: clean
