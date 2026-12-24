CXX ?= c++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(SOURCES:.cpp=.o)

geo-writer: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@

src/%.o: src/%.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

.PHONY: test stress benchmark clean
test: geo-writer
	sh tests/run.sh
stress: geo-writer
	python3 tests/stress.py
benchmark: geo-writer
	python3 tests/benchmark.py
clean:
	rm -f geo-writer src/*.o src/*.d
