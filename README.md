# Mini Game Inventory Manager

**Problem:** insert, search and delete weapon records by ID (N = 10k to 100k).
**Compared:** Doubly Linked List, AVL Tree, Hash Table (linear probing), all written from scratch.

## Build and run (Qt 5 or 6)
Qt Creator: open `CMakeLists.txt`, choose a kit, select Release, press Run.

Command line:

    cmake -B build -DCMAKE_PREFIX_PATH=<path to Qt kit>
    cmake --build build --config Release
    ./build/MiniGameInventoryManager            # GUI
    ./build/MiniGameInventoryManager --bench    # writes results.csv

Dataset: press **Generate data**, or run `python data_scripts/generate_dataset.py` and load `weapons.txt`.

## Summary at N = 100,000 (Linux, g++ 13.3 -O3)
| Structure | 10k searches ms | 10k mixed ms | Peak MB |
|---|---|---|---|
| LinkedList | 6675.931 | 10025.983 | 9.92 |
| AVLTree | 1.917 | 4.422 | 10.68 |
| HashTable | 0.581 | 0.801 | 36.00 |


