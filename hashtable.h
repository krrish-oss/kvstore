#pragma once
#include <string>
#include <vector>
#include <list>

class HashTable {
public:
    explicit HashTable(size_t capacity = 16);
    void set(const std::string& key, const std::string& value);
    bool get(const std::string& key, std::string& out);
    bool del(const std::string& key);
    bool exists(const std::string& key);
    bool expire(const std::string& key, long long seconds);
    long long ttl(const std::string& key);
    void purgeExpired();
    size_t size() const { return count_; }
    size_t capacity() const { return buckets_.size(); }

    bool save(const std::string& filename) const;
    bool load(const std::string& filename);

    bool begin();
    bool commit();
    bool rollback();
    bool inTransaction() const { return inTx_; }

private:
    struct Entry {
        std::string key;
        std::string value;
        long long expireAt = 0;   // unix time in seconds, 0 = never expires
    };
    using Bucket = std::list<Entry>;
    std::vector<Bucket> buckets_;
    size_t count_ = 0;

    // one record of what a key looked like before a change
    struct Undo {
        std::string key;
        bool existed = false;
        std::string value;
        long long expireAt = 0;
    };
    std::vector<Undo> undoLog_;
    bool inTx_ = false;

    size_t rawhash(const std::string& key) const;
    void resize();
    void put(const std::string& key, const std::string& value, long long expireAt);
    Entry* find(const std::string& key);   // removes the entry if it has expired
    void record(const std::string& key);   // saves the key's old state if in a transaction
    static long long nowSec();
    static bool isExpired(const Entry& e);
};