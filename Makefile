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
	@set -e; bin=$$(mktemp); trap 'rm -f "$$bin"' EXIT; \
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 tests/sampling.cpp src/scene.o src/symmetry.o src/geometry.o src/rewrite.o src/simplify.o -o "$$bin"; \
	"$$bin"
	@set -e; bin=$$(mktemp); trap 'rm -f "$$bin"' EXIT; \
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 tests/relax.cpp $(filter-out src/main.o,$(OBJECTS)) $(LDFLAGS) -o "$$bin"; \
	"$$bin"
	@set -e; bin=$$(mktemp); trap 'rm -f "$$bin"' EXIT; \
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 tests/collate.cpp $(filter-out src/main.o,$(OBJECTS)) $(LDFLAGS) -o "$$bin"; \
	"$$bin"
	sh tests/run.sh
	$(MAKE) test-tangency

.PHONY: test-tangency
test-tangency: src/scene.o src/symmetry.o src/geometry.o src/tangency.o
	@set -e; bin=$$(mktemp); trap 'rm -f "$$bin"' EXIT; \
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 tests/tangency.cpp $^ $(LDFLAGS) -o "$$bin"; \
	"$$bin" $(BENCH)
stress: geo-writer
	python3 tests/stress.py
benchmark: geo-writer
	python3 tests/benchmark.py
clean:
	rm -f geo-writer src/*.o src/*.d

.PHONY: stress-cleanup
stress-cleanup: src/scene.o src/symmetry.o src/geometry.o src/rewrite.o src/simplify.o
	@set -e; bin=$$(mktemp); trap 'rm -f "$$bin"' EXIT; \
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 tests/rewrite_stress.cpp $^ $(LDFLAGS) -o "$$bin"; \
	"$$bin"

EMXX ?= em++
WEB_SOURCES := $(filter-out src/main.cpp,$(SOURCES)) web/bridge.cpp
.PHONY: web
web:
	$(EMXX) -std=c++20 -O3 -fexceptions $(WEB_SOURCES) --no-entry \
	  -sMODULARIZE=1 -sEXPORT_ES6=1 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=8388608 \
	  -sEXPORTED_FUNCTIONS=_geometry -sEXPORTED_RUNTIME_METHODS=ccall,FS \
	  --embed-file rules@/rules --embed-file simplifications@/simplifications \
	  -o web/engine.mjs
