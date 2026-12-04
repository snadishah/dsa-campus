# Viva guide

Read this once, then open the app and do the three-minute demo two or three times. If you can explain sections 2, 3 and 5 without looking, you are ready.

## 1. A demo in three minutes

1. Open `dist/index.html`. Say: "The title is an array, and selection sort puts it in order. This runs in our own C++."
2. Press **Learn a topic**, then **AVL tree**. Say: "On the left is the explanation, in the middle the diagram, on the right the code."
3. Press `insert` with 42. Stop it, go two steps back, and go on. Say: "50 leans too far to the left, so the code rotates. I can go back because every change is written down."
4. Press **3D**. Say: "It is the same step, now with books in the Central Library." Press **Diagram** to go back.
5. Go to **Topics**, then **Exercises**, then **Add at the end of a list**. Write the code without the case of the empty list and press **Check my code**. Say: "It tested hundreds of examples and found the smallest one that breaks my code, with the step where it happens."
6. Go back to the front page or press **Walk the campus**, then **Find the way** and **A\***. Say: "The roads are a graph with 3229 crossings. Dijkstra looks in all directions. A\* also looks at the direction, so it needs fewer crossings."
7. If there is time, open **Game** and play level 2, the plates. Say: "Here the player is the algorithm."

If you show it on a projector, press **Class mode** in step 3.

## 2. The project in five sentences

- The engine is written in C++17. It has all the data structures, the algorithms, the game rules and the lessons.
- It uses no ready-made containers. `Vec`, `Str`, `HashMap`, `AvlMap`, `MinHeap`, `Queue`, `Stack`, `Trie` and `Graph` are all in `engine/ds/`.
- Emscripten compiles the engine to WebAssembly, so that it runs in the browser.
- The screen is JavaScript with three.js. It only draws, and it knows nothing about trees or queues.
- The C++ in the lessons is read and run by our own machine in `engine/vm/`, and this is why you can stop, go back and change the code.

## 3. What happens when you press `enqueue`

1. The screen sends the text `enqueue(80)` to the function `api_run` in `engine/api.cpp`.
2. The **lexer** (`vm/lexer.cpp`) cuts the text into words: `enqueue`, `(`, `80`, `)`.
3. The **parser** (`vm/parser.cpp`) makes a syntax tree from the words.
4. The **machine** (`vm/vm.cpp`) walks over the tree and runs it. It has its own memory with globals, stack and heap.
5. Every change in the memory is written to a log, with the value before and the value after. Every line becomes one step.
6. For the step you are looking at, `picture/lesson_picture.cpp` works out where everything stands: 80 is in box 7, the sign `rear` is next to it. It does this two times, once for the diagram and once for the campus.
7. The screen gets this as JSON. If 80 is already there, it moves to the new place. If not, it appears. A thing has the same name in the diagram and in 3D, so it can fly from one to the other.

One step back means: take the last changes out of the log and put the old values back.

## 4. The structures

"Where" is the place in the campus. "Own use" is where the app needs the structure itself.

| Structure | Where | Cost | Own use |
| --- | --- | --- | --- |
| Array | Zakariya Hostel | read O(1), insert in the middle O(n) | `vec.h`, everywhere |
| Linked list | NUST Trail | insert at the head O(1), find O(n) | the chains of the hash table |
| Stack | C1 Cafe | push and pop O(1) | the pile in level 2 |
| Queue | C2 Cafe | enqueue and dequeue O(1) | BFS on the map, finding lost memory |
| Binary search | Exam Centre | O(log n) | the speed test |
| Sorting | Convocation Ground | O(n²) or O(n log n) | the race and the speed test |
| Binary search tree | Central Library | O(height), O(n) at worst | the speed test |
| AVL tree | Central Library | O(log n) always | all blocks made with `new`, by address |
| Heap | Medical Centre | insert and remove O(log n), look O(1) | Dijkstra, A\*, choosing the next viva question |
| Hash table | SEECS Parking | O(1) on average, O(n) at worst | all names in your C++, joining roads to crossings |
| Trie | S3H | O(length of the word) | the search box |
| Graph | NUST Shuttle | BFS and DFS O(V + E) with lists, O(V²) with a matrix as in the lesson | the roads of the campus, also for the cars that drive around |
| Disjoint sets | Energy Centre | almost O(1) | leaving out roads that lead nowhere |
| Topological sort | Admin Block | O(V + E) | the order of the levels |
| Huffman tree | RIMMS | O(n log n) | checking your answer in level 12 |
| Segment tree | SEECS | O(log n) | |

## 5. Questions about the structures

**Why is the queue circular?**
In a normal array queue, the places at the front stay empty after people leave. With `rear = (rear + 1) % SIZE`, the next place after the last one is place 0, so the empty places are used again.

**How do you know that a circular queue is full?**
`(rear + 1) % SIZE == front`. If `front` is -1, it is empty.

**Why is `push` on a growing array O(1), although it sometimes copies everything?**
The array gets twice as big each time. For n pushes, all copies together are 1 + 2 + 4 + … , which is less than 2n. So one push costs O(1) on average. This is called amortised cost.

**Why do you need an AVL tree if you have a binary search tree?**
If the numbers come in sorted order, a plain search tree becomes one long line and every search is O(n). An AVL tree rotates as soon as the two sides differ by more than 1, so the height stays about log n.

**What are the four cases of rotation?**
Left-left: rotate right once. Right-right: rotate left once. Left-right: rotate the child left, then the node right. Right-left: rotate the child right, then the node left.

**How do you delete a node with two children from a search tree?**
Copy the smallest key from the right side into it, then delete that smallest node. It has at most one child.

**Why is a heap kept in an array?**
It is always full from left to right, so there are no holes. The parent of place i is (i - 1) / 2 and the children are 2i + 1 and 2i + 2. No pointers are needed.

**Why is building a heap O(n) and not O(n log n)?**
Half of the nodes are at the bottom and do not move. A quarter move at most one level, an eighth at most two. The sum is less than 2n.

**What is a collision in a hash table, and how do you handle it?**
Two keys get the same place. With chaining, each place holds a linked list. With linear probing, you take the next free place. SEECS Parking shows both.

**Why does linear probing need a special mark when a car leaves?**
A search stops at an empty place. If the place simply became empty, cars that were parked further on could not be found any more. So the place is marked as "was used".

**What does your own hash table do when it gets full?**
When there are more items than places, it makes twice as many places and puts every item in again. So the chains stay short.

**When does Dijkstra not work?**
When a road has a negative length. Dijkstra never looks again at a stop that is finished, and with negative roads a better way could still come.

**What is the difference between Dijkstra, A\* and BFS?**
BFS finds the way with the fewest crossings, not the shortest way. Dijkstra finds the shortest way and looks in all directions. A\* adds the straight distance to the goal, so it looks in the right direction first. It also finds the shortest way, because the straight distance is never longer than the road.

**Prim or Kruskal?**
Both find the cheapest set of cables that joins everything. Prim grows one tree. Kruskal takes the cheapest cable of all that does not close a circle, and finds out with disjoint sets.

**Can a topological sort always be done?**
Only if there is no circle. If course A needs B and B needs A, nobody can begin.

**Quick sort is O(n²) at worst. Why is it used?**
The worst case is rare if the pivot is chosen well, and it needs no second array. In the speed test you can see that it is the fastest of the six on random numbers.

## 6. Questions about the project

**Why did you not use `vector` and `map`?**
Because the course is about building them. The engine uses only small things from the standard library, such as `std::move`, `std::swap`, `cmath`, `printf` and `strlen`.

**Why WebAssembly?**
The program is C++, but it should open on any laptop with a double click. WebAssembly lets the browser run compiled C++.

**How can you step backwards?**
Every write into the memory is saved with the old and the new value. Going back puts the old values back in reverse order. It is the same idea as Undo.

**How do you find a memory leak?**
Start at all variables and follow every pointer with a breadth-first walk. A block that nobody reaches is lost.

**How do you know that your C++ machine is right?**
`make test` compiles each lesson with the real compiler and also runs it on our machine. The output must be the same.

**How does the app find the mistake in a student's code?**
It runs the student's code and the right solution on the same example and compares the result, the return value, what was printed, and whether memory was lost. The examples are random. The first ones are very small, because empty and tiny cases break most code, and then they get bigger. There are 300.

**And how does it find the smallest example?**
It takes the example that failed and leaves out one number or one call. If the code still fails, it keeps the shorter example and tries again, until nothing can be left out. At the end it changes the numbers to 10, 20, 30, because they are easier to read. This is a greedy method: the result is small, but it is not proved that no smaller one exists.

**How does it know the step where it goes wrong?**
If the code crashes, it is the last step. If a node gets lost, it goes through the steps and looks for the first one after which nobody points at it any more. In other cases it shows the end of the function.

**Can it be fooled?**
Yes. Tests can show that code is wrong, but 300 right results are no proof that it is always right.

**What can your C++ machine not do?**
Templates, inheritance, exceptions and the containers of the standard library. It is made for the programs of this course.

**How do you find the best result of a level?**
The engine runs the real algorithm on the same numbers. In the tests, a small robot plays each level 60 times and must get three stars each time.

**Where does the map come from?**
From OpenStreetMap. A small Python script (`map/make_map.py`) turns it into a text file, and the C++ reads this file.

**What would you add next?**
Red-black trees and B-trees, and a page where the teacher can write a new exercise in the app. Now it is a normal C++ file with a few notes in comments, and you have to run `make` after adding it.

## 7. If you want to change something

- A lesson: open the file in `lessons/`, change it, and run `make`. The lines that start with `//@` name the buttons and say how to draw it.
- An explanation on the left of a diagram: `lessons/explain.txt`.
- An exercise: the files in `exercises/`. The README shows how to add one.
- The words of a guided tour: `lessons/tours.txt`.
- The places on the map: `map/places.txt`.
- A viva question: `engine/learn/bank.cpp`. The first answer is the right one; the app mixes them.
