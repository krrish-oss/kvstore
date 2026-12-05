# kvstore

A Redis-like in-memory key-value store written in C++ from scratch.

## Features
- Custom hash table with chaining (no unordered_map)
- Automatic resizing when the load factor passes 0.75
- Persistence: data is saved to a file and loaded on startup
- Command-line interface

## Commands
| Command | What it does |
|---|---|
| SET key value | Store a value (values can contain spaces) |
| GET key | Read a value, or (nil) if missing |
| DEL key | Delete a key |
| EXISTS key | 1 if the key exists, otherwise 0 |
| STATS | Show number of keys and table capacity |
| SAVE | Write all data to data.db |
| LOAD | Read data.db into the table |
| EXIT | Quit |

## Build and run
g++ -std=c++17 -Wall main.cpp hashtable.cpp -o kvstore
./kvstore

(On Windows PowerShell, run `.\kvstore`.)

## How it works
- Keys are hashed with djb2, and collisions are handled with chaining.
- When keys divided by buckets goes above 0.75, the table doubles and every entry is rehashed, because an entry's position depends on the table size.
- The save file stores each entry as: key length, value length, then the key and value text. This lets values contain spaces without any escaping.

## Roadmap
- [x] Hash table with collision handling
- [x] Dynamic resizing
- [x] Save/load to file
- [ ] Key expiry (EXPIRE, TTL)
- [ ] Transactions (BEGIN, COMMIT, ROLLBACK)