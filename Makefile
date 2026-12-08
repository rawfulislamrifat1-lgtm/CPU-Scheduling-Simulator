
CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2
TARGET = scheduler

all: $(TARGET)

$(TARGET): src/main.cpp
	$(CXX) $(CXXFLAGS) src/main.cpp -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
