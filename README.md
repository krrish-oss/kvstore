# kvstore

A Redis-like in-memory key-value store written in C++ from scratch.

## Demo
![kvstore demo](demo.gif)

## Features
- Custom hash table with chaining (no `unordered_map`)
- Automatic resizing when the load factor passes 0.75
- Persistence: data is saved to a file and loaded on startup
- Key expiry with `EXPIRE` and `TTL`, and expiry survives restarts
- Transactions with `BEGIN`, `COMMIT` and `ROLLBACK` (undo log)
- Automated tests
- Command-line interface

## Commands
| Command | What it does |
|---|---|
| `SET key value` | Store a value (values can contain spaces) |
| `GET key` | Read a value, or `(nil)` if missing or expired |
| `DEL key` | Delete a key |
| `EXISTS key` | 1 if the key exists, otherwise 0 |
| `EXPIRE key seconds` | Delete the key automatically after the given time |
| `TTL key` | Seconds left (-1 = no expiry, -2 = key missing) |
| `BEGIN` | Start a transaction |
| `COMMIT` | Keep all changes made since `BEGIN` |
| `ROLLBACK` | Undo all changes made since `BEGIN` |
| `STATS` | Show number of keys and table capacity |
| `SAVE` | Write all data to `data.db` |
| `LOAD` | Read `data.db` into the table |
| `EXIT` | Quit |

## Build and run
```
g++ -std=c++17 -Wall main.cpp hashtable.cpp -o kvstore
./kvstore
```
On Windows PowerShell, run `.\kvstore` instead of `./kvstore`.

## Example session
```
kvstore> SET a 1
OK
kvstore> BEGIN
OK
kvstore(tx)> SET a 100
OK
kvstore(tx)> ROLLBACK
OK
kvstore> GET a
1
kvstore> EXPIRE a 30
1
kvstore> TTL a
29
kvstore> SAVE
OK
```

## How it works
- **Hashing:** keys are hashed with djb2, and collisions are handled with chaining.
- **Resizing:** when keys divided by buckets goes above 0.75, the table doubles and every entry is rehashed, because an entry's position depends on the table size.
- **Persistence:** each entry is saved as expiry time, key length, value length, then the key and value text. Storing lengths first lets values contain spaces without any escaping.
- **Expiry:** each entry stores the Unix time at which it expires. Expired keys are removed lazily, when they are next accessed, and `STATS` also sweeps the whole table. Expired keys are skipped when the file is loaded.
- **Transactions:** inside a transaction, the previous state of each key is recorded before it changes. `ROLLBACK` replays these records in reverse order to restore the data, and `COMMIT` discards them. Transactions do not nest, and `SAVE` and `LOAD` are blocked while one is open.

## Project structure
```
hashtable.h     HashTable class declaration
hashtable.cpp   hash table, expiry, persistence and transactions
main.cpp        command-line interface
tests.cpp       automated tests
DESIGN.md       design decisions and trade-offs
demo.gif        short terminal demo
```

## Tests
```
g++ -std=c++17 -Wall tests.cpp hashtable.cpp -o tests
./tests
```
The tests cover basic operations, resizing with 1000 keys, expiry, save/load and transactions. Last run: 13 tests, 73 checks, all passing.

## Design
See [DESIGN.md](DESIGN.md) for the design decisions and trade-offs.

## Limitations
- Single user and single thread, so there is no isolation between transactions.
- Data is only written to disk when `SAVE` is used, and transactions are not crash-safe.

## Roadmap
- [x] Hash table with collision handling
- [x] Dynamic resizing
- [x] Save/load to file
- [x] Key expiry (`EXPIRE`, `TTL`)
- [x] Transactions (`BEGIN`, `COMMIT`, `ROLLBACK`)
- [x] Automated tests
- [x] Design write-up
- [x] Demo GIF
