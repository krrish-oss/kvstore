# kvstore

A Redis-like in-memory key-value store written in C++ from scratch.

## Features
- Custom hash table with chaining (no unordered_map)
- Automatic resizing when load factor passes 0.75
- Command-line interface: SET, GET, DEL, EXISTS, STATS

## Build and run
g++ -std=c++17 -Wall main.cpp hashtable.cpp -o kvstore
./kvstore

## Roadmap
- [x] Hash table with collision handling
- [x] Dynamic resizing
- [ ] Save/load to file
- [ ] Key expiry
- [ ] Transactions
