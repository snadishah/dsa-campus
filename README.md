# DSA Campus

The real NUST H-12 campus in 3D, where every place runs on a data structure. Walk into a cafe, press a button, and watch the C++ behind it run line by line, forwards and backwards.

Semester project for CS-250, Data Structures and Algorithms.

![The campus](docs/campus.jpg)

## What you can do

**Walk in and watch the code.** There are 16 places with 25 lessons. Students at C2 Cafe are a circular queue, books in the Central Library are a search tree, cars at SEECS Parking are a hash table. Every button runs real C++. You can stop, go back one step, change the code and run it again.

![Inserting into an AVL tree](docs/tree.jpg)

**Find your way on real roads.** Choose two places. Dijkstra, A* and BFS look for the way on the real roads of the campus, a graph with 3229 crossings, and you see every road that they tried.

![Dijkstra from Gate 1 to SEECS](docs/route.jpg)

**Be the algorithm.** The game has 12 levels. You do by hand what the code does: turn a linked list around, rotate an AVL tree, park cars with open addressing, drive the shuttle like Dijkstra.

![The shuttle level](docs/game.jpg)

**Race and measure.** Six sorting methods race on the same list. The speed test then runs the same C++ on up to 256,000 items and draws the times that your computer needed.

![Measured times](docs/speed.jpg)

**Practise for the viva.** Questions that you get wrong come back sooner. Some of them ask what a program prints. These are made up on the spot, and the answer comes from running the program.

**Write your own C++.** At SEECS you can write any small program. Everything that you build with pointers is drawn. Memory leaks, dangling pointers and deleting twice are found and explained.

## Run it

The finished app is in `dist/`. Open `dist/index.html` with a double click. It needs no internet and no installation, only Chrome, Edge, Firefox or Safari on a laptop.

To build it yourself you need a C++17 compiler, [Emscripten](https://emscripten.org) and [Node](https://nodejs.org):

```bash
make
```

```bash
make serve
```

```bash
make test
```

`make serve` opens the app on http://localhost:8080. `make test` only needs the C++ compiler.

## How it is built

```
 screen/   JavaScript, three.js     draws things and moves them, knows nothing about trees or queues
    |  ^
    |  |   api.cpp: a function call goes in, JSON comes out
    v  |
 engine/   C++17, compiled to WebAssembly
    ds/       our own structures: no vector, map, queue or string from the standard library
    vm/       our own small C++: reads your code, runs it, and can undo every step
    picture/  works out what stands where on the floor, for every single step
    game/     the rules of the 12 levels
    campus/   the map, the route finder, the search box
    learn/    the lessons, the sorting race, the viva questions
 lessons/  the 26 C++ files that you see in the app, normal programs that g++ can compile
 map/      the campus, made from OpenStreetMap
 tests/    18,000 checks
```

The structures are not only shown. The app needs them itself:

| When you ...                | this works behind it                     | file                                                   |
| --------------------------- | ---------------------------------------- | ------------------------------------------------------ |
| type in the search box      | trie, and edit distance for wrong spelling | [trie.h](engine/ds/trie.h)                           |
| ask for the way             | graph and min-heap                       | [graph.h](engine/ds/graph.h), [heap.h](engine/ds/heap.h) |
| load the map                | disjoint sets, to leave out roads that lead nowhere | [graph.h](engine/ds/graph.h)                |
| run C++                     | hash table for all names                 | [hashmap.h](engine/ds/hashmap.h)                       |
| use `new` and `delete`      | AVL tree of all blocks, by address       | [avl.h](engine/ds/avl.h)                               |
| lose a block of memory      | breadth-first walk with a queue          | [queue.h](engine/ds/queue.h)                           |
| go one step back            | array that is used as an undo list       | [vec.h](engine/ds/vec.h)                               |
| practise for the viva       | min-heap, the question that is due first | [heap.h](engine/ds/heap.h)                             |
| look at the list of levels  | topological sort                         | [graph.h](engine/ds/graph.h)                           |

[docs/VIVA.md](docs/VIVA.md) explains the whole project in easy words, with the questions that an examiner may ask.

## How it is tested

- The hash table and the AVL tree go through thousands of random operations and are compared with a plain array. The other structures are checked on known answers.
- Every lesson is run twice, once by the real compiler and once by our own machine. Both must print the same.
- A small robot plays each level of the game 60 times with different numbers, and must win with three stars every time.
- Every lesson is run to the end and back to the start, and the memory must be the same again.

## Credits

Map data © [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors, under the ODbL licence. Place names were checked with the [NUST orientation map](https://orientation.nust.edu.pk/map). The buildings stand where they really are, but their heights and the insides of the places are simplified.

3D drawing by [three.js](https://threejs.org). The font is Atkinson Hyperlegible Next.
