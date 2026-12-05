# kvstore

A Redis-like in-memory key-value store written in C++ from scratch.

## Features
- Custom hash table with chaining (no unordered_map)
- Automatic resizing when the load factor passes 0.75
- Persistence: data is saved to a file and loaded on startup
- Key expiry with EXPIRE and TTL, and expiry survives restarts
- Command-line interface

## Commands
| Command | What it does |
|---|---|
| SET key value | Store a value (values can contain spaces) |
| GET key | Read a value, or (nil) if missing or expired |
| DEL key | Delete a key |
| EXISTS key | 1 if the key exists, otherwise 0 |
| EXPIRE key seconds | Delete the key automatically after the given time |
| TTL key | Seconds left (-1 = no expiry, -2 = key missing) |
| STATS | Show number of keys and table capacity |
| SAVE | Write all data to data.db |
| LOAD | Read data.db into the table |
| EXIT | Quit |

## Build and run
g++ -std=c++17 -Wall main.cpp hashtable.cpp -o kvstore
./kvstore

(On Windows PowerShell, run `.\kvstore`.)

## Example session
kvstore> SET name Krrish
OK
kvstore> EXPIRE name 30
1
kvstore> TTL name
29
kvstore> SAVE
OK

## How it works
- **Hashing:** keys are hashed with djb2, and collisions are handled with chaining.
- **Resizing:** when keys divided by buckets goes above 0.75, the table doubles and every entry is rehashed, because an entry's position depends on the table size.
- **Persistence:** the save file stores each entry as: expiry time, key length, value length, then the key and value text. Storing lengths first lets values contain spaces without any escaping.
- **Expiry:** each entry stores the Unix time at which it expires. Expired keys are removed lazily, when they are next accessed, and STATS also sweeps the whole table. Expired keys are skipped when the file is