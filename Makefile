# DSA Campus
#   make          builds the app into dist/ (needs Emscripten and Node)
#   make serve    opens it on http://localhost:8080
#   make test     runs every test with your normal C++ compiler
#   ./build/run lessons/queue.cpp    runs a lesson in our own C++ machine, in the terminal

CXXFLAGS = -std=c++17 -O1 -g -Wall -Wextra -MMD -MP
ENGINE   = $(wildcard engine/*/*.cpp)
DATA     = build/lessons_data.cpp build/sources_data.cpp build/map_data.cpp build/exercises_data.cpp
NATIVE   = $(patsubst %.cpp,build/n/%.o,$(ENGINE) $(DATA))
TESTS    = $(patsubst %.cpp,build/n/%.o,$(wildcard tests/*.cpp)) build/n/engine/api.o
WASM     = $(patsubst %.cpp,build/w/%.o,$(ENGINE) $(DATA) engine/api.cpp)
EMFLAGS  = -std=c++17 -O2 -Wall -Wextra -fno-exceptions -fno-rtti -MMD -MP
EMLINK   = -O2 -sMODULARIZE -sEXPORT_ES6 -sEXPORT_NAME=Engine -sSINGLE_FILE -sSTACK_SIZE=8MB -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=48MB \
           -sENVIRONMENT=web -sFILESYSTEM=0 -sEXPORTED_RUNTIME_METHODS=ccall --no-entry

.PHONY: all serve test clean publish
all: dist/app.js
dist/engine.js: $(WASM)
	@mkdir -p dist
	em++ $(WASM) $(EMLINK) -o $@
dist/app.js: dist/engine.js $(wildcard screen/*) node_modules
	node tools/build.mjs
node_modules: package.json
	npm install --no-audit --no-fund
	@touch node_modules

build/w/%.o: %.cpp
	@mkdir -p $(dir $@)
	em++ $(EMFLAGS) -c $< -o $@
build/n/%.o: %.cpp
	@mkdir -p $(dir $@)
	c++ $(CXXFLAGS) -c $< -o $@

# the lessons, the map and our own source code travel inside the program
build/embed: tools/embed.cpp
	@mkdir -p build
	c++ -std=c++17 $< -o $@
build/lessons_data.cpp: build/embed $(wildcard lessons/*.cpp)
	./build/embed LESSON $(wildcard lessons/*.cpp) > $@
build/sources_data.cpp: build/embed $(wildcard engine/ds/*.h)
	./build/embed SOURCE $(wildcard engine/ds/*.h) > $@
build/exercises_data.cpp: build/embed $(wildcard exercises/*.cpp)
	./build/embed EXERCISE $(wildcard exercises/*.cpp) > $@
build/map_data.cpp: build/embed map/campus.txt map/places.txt lessons/tours.txt lessons/explain.txt
	./build/embed DATA map/campus.txt map/places.txt lessons/tours.txt lessons/explain.txt > $@

build/tests: $(NATIVE) $(TESTS)
	c++ $^ -o $@
build/run: $(NATIVE) build/n/tools/cli.o
	c++ $^ -o $@
test: build/tests build/run
	./build/tests
	./tests/agree.sh
serve: all
	python3 -m http.server 8080 --bind 127.0.0.1 -d dist
clean:
	rm -rf build dist

-include $(NATIVE:.o=.d) $(TESTS:.o=.d) $(WASM:.o=.d) build/n/tools/cli.d

# puts the committed dist/ online (GitHub Pages)
publish:
	git subtree push --prefix dist origin gh-pages
