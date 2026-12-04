# DSA Campus

An app for learning data structures and algorithms. Every topic has a short explanation, a diagram and C++ code that really runs, line by line, forwards and backwards. One click turns the diagram into 3D, at a place on the real NUST H-12 campus.

**Open it: https://snadishah.github.io/dsa-campus/** (Chrome, Edge, Firefox or Safari on a laptop)

Semester project for CS-250, Data Structures and Algorithms.

![The front page. Our own C++ sorts the letters of the title.](docs/start.jpg)

## What you can do

**Learn a topic.** On the left is what it is, how it works, what it costs and when to use it. In the middle is the diagram, on the right the C++. Press a function, and the line that runs, the diagram and the text move together. You can stop, go back one step, change the code and run it again. There are 25 topics, from the array to Huffman coding.

![Inserting into an AVL tree](docs/plain.jpg)

**Write it yourself.** In 12 exercises you write the missing function. The app runs your code on 300 examples and compares it with the right solution. If something is different, it looks for the smallest example that still goes wrong, and shows you the step where it happens.

![The app found a mistake with a pointer](docs/exercise.jpg)

**Walk the campus.** The same 25 topics are at 16 places. Students at C2 Cafe are a circular queue, books in the Central Library are a search tree, cars at SEECS Parking are a hash table. The switch **Diagram | 3D** keeps the step that you are looking at.

![The same step of the AVL tree in the Central Library](docs/tree.jpg)

![The campus](docs/campus.jpg)

**Find your way on real roads.** Choose two places. Dijkstra, A* and BFS look for the way on the real roads of the campus, a graph with 3229 crossings, and you see every road that they tried.

![Dijkstra from Gate 1 to SEECS](docs/route.jpg)

**Be the algorithm.** The game has 12 levels. You do by hand what the code does: turn a linked list around, rotate an AVL tree, park cars with open addressing, drive the shuttle like Dijkstra.

![The shuttle level](docs/game.jpg)

**Race and measure.** Six sorting methods race on the same list. The speed test then runs the same C++ on up to 256,000 items and draws the times that your computer needed.

![Measured times](docs/speed.jpg)

**Practise for the viva.** Questions that you get wrong come back sooner. Some of them ask what a program prints. These are made up on the spot, and the answer comes from running the program.

**Write your own C++.** At SEECS you can write any small program. Everything that you build with pointers is drawn. Memory leaks, dangling pointers and deleting twice are found and explained.

## For teachers

- **Class mode** (above every diagram) makes the text big for the projector. Before each step the app asks what happens next. The right arrow key shows the question, and then the answer.
- **Copy link** gives an address that opens the same topic with the same numbers at the same step. Send the link from the online app, so that it also opens for other people.
- **A new exercise** is one normal C++ file with the right solution in it. Put it into `exercises/` and run `make`. The app makes the empty version, the tests and the messages by itself:

```cpp
//@ name Add at the end of a list
//@ topic singly
//@ level 1
//@ about Write `addTail`. It makes a new node with `value` and puts it at the end of the list.
//@ watch head
//@ make addHead(?) 0-4
//@ try addTail(?)
```

These lines stand at the top. `watch` names what has to be right at the end. `make` builds an example, here with 0 to 4 nodes. `try` is the call that is tested, and `?` is a random number. `//@ write addTail` above the function says which part the student has to write.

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

`make serve` opens the app on http://localhost:8080. `make test` only needs the C++ compiler. After a commit, `make publish` puts the new version online.

## How it is built

```
 screen/   JavaScript, three.js     draws things and moves them, knows nothing about trees or queues
    |  ^
    |  |   api.cpp: a function call goes in, JSON comes out
    v  |
 engine/   C++17, compiled to WebAssembly
    ds/       our own structures: no vector, map, queue or string from the standard library
    vm/       our own small C++: reads your code, runs it, and can undo every step
    picture/  works out what stands where, for every single step, as a diagram and in 3D
    game/     the rules of the 12 levels
    campus/   the map, the route finder, the search box
    learn/    the lessons, the exercise checker, the sorting race, the viva questions
 lessons/  the 26 C++ files that you see in the app, normal programs that g++ can compile
 exercises/  the 12 exercises, also normal C++ files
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
- In the diagrams of all lessons, no box may lie on another one.
- The checker gets the right solution of every exercise, the empty version, and ten typical mistakes. It must accept the first and find something wrong in all others.

## Credits

Map data © [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors, under the ODbL licence. Place names were checked with the [NUST orientation map](https://orientation.nust.edu.pk/map). The buildings stand where they really are, but their heights, their walls and the insides of the places are simplified.

3D drawing by [three.js](https://threejs.org). The font is Atkinson Hyperlegible Next.
