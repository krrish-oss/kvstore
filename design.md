# Design notes

kvstore is a small Redis-like key-value store in C++. This document explains the main design decisions and their trade-offs.

## 1. Hash table with chaining

The table is a `std::vector` of buckets, and each bucket is a `std::list` of entries. A key's bucket is `hash(key) % bucketCount`.

**Why chaining?** Collisions are unavoidable, and chaining is the simplest way to handle them: a colliding key is just added to the same bucket's list. Deleting is easy too, because there is nothing to shift. Open addressing uses memory more efficiently and is friendlier to the CPU cache, but deletion needs tombstones, and performance drops sharply when the table gets full.

**Complexity:** lookups, inserts and deletes are O(1) on average. In the worst case, when every key lands in one bucket, they degrade to O(n).

**Hash function:** djb2 (`h = h * 33 + c`, starting at 5381). It is fast, simple and spreads typical string keys well. It is not designed to resist an attacker who picks keys that collide on purpose.

## 2. Load factor and resizing

When `keys / buckets` would go above 0.75, the table doubles its bucket count.

**Why 0.75?** It is a common compromise. A lower number wastes memory on empty buckets, and a higher number makes the chains longer and lookups slower.

**Why rehash instead of copying the old buckets?** An entry's position depends on the number of buckets. With a different bucket count, the same key belongs in a different bucket. Every entry has to be moved to `hash(key) % newCapacity`.

**Cost:** one resize is O(n), but because the table doubles each time, the cost spread over all inserts is O(1) per insert (amortized).

**A bug I hit:** my first version of `resize()` used the old bucket count while moving entries, so keys went into the wrong buckets and `GET` could no longer find them. The fix was to split the hash into a raw number and apply `% size` at each call site. A test with 1,000 keys now guards against this.

## 3. Persistence

`SAVE` writes one line per entry: `expireAt keyLength valueLength keyvalue`. `LOAD` reads the lengths first and then reads exactly that many characters.

**Why lengths first?** The reader knows exactly where the key and value end, so values can contain spaces or any other characters without escaping or a delimiter that could appear in the data. Real systems use the same idea.

**Trade-offs:** data is only written when `SAVE` is called, so a crash loses unsaved changes. The file is a plain text-like format that is easy to inspect, but a binary format would be more compact.

## 4. Key expiry

`EXPIRE key seconds` stores an absolute Unix timestamp (`expireAt`) in the entry, and 0 means no expiry.

**Why an absolute time instead of a countdown?** It survives a save and a restart: the deadline is written to the file, and the countdown continues instead of starting over.

**Lazy expiry:** there is no background thread. An expired key is removed when it is next looked up, and it is treated as missing. `STATS` also runs `purgeExpired()` to sweep the whole table. Expired keys are skipped when the file is loaded.

**Trade-off:** expired keys that nobody touches keep using memory until a sweep. Redis makes the same trade-off and adds a periodic background sampler. A plain `SET` clears an existing expiry, as in Redis.

## 5. Transactions

`BEGIN` starts recording. Before every change (`SET`, `DEL`, `EXPIRE`), the key's previous state is saved to an undo log: whether it existed, its value and its expiry.

- `COMMIT` discards the log, because the changes are already in the table.
- `ROLLBACK` replays the log in reverse order and restores each key. Reverse order matters: if a key changes twice, the oldest state must be restored last.

**Cost:** each change costs one extra log entry, and a rollback is proportional to the number of changes, not to the size of the table.

**Limits:** transactions do not nest. `SAVE` and `LOAD` are blocked while one is open, so uncommitted data never reaches the file. There is no isolation, because the store is single-user and single-threaded. It is also not crash-safe, because the undo log lives only in memory.

## 6. Testing

`tests.cpp` has 13 tests with 73 checks and no framework. They cover basic operations, overwriting, values with spaces, resizing with 1,000 keys, expiry, save and load, and every rollback case (two changes to one key, delete then set, expiry changes, error cases).

## 7. What I would do next

- **Thread safety:** add a mutex, or shard the table across several locks.
- **Crash safety:** replace manual `SAVE` with an append-only write-ahead log, so every change is recorded before it is applied.
- **Expiry:** add a background sampler or a min-heap of deadlines so expired keys are freed without being touched.
- **Table:** try open addressing with a better hash function and compare the speed.
- **Data types:** add lists and counters (`INCR`) beyond plain strings.
- **Networking:** serve the commands over TCP so other programs can connect.