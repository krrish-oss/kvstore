#include "hashtable.h"

HashTable::HashTable(size_t capacity) : buckets_(capacity) {}

size_t HashTable::hash(const std::string& key) const {
    // djb2
    size_t h = 5381;
    for (unsigned char c : key) h = h * 33 + c;
    return h % buckets_.size();
}

void HashTable::set(const std::string& key, const std::string& value) {
    auto& bucket = buckets_[hash(key)];
    for (auto& kv : bucket) {
        if (kv.first == key) { kv.second = value; return; }
    }
    bucket.emplace_back(key, value);
    ++count_;
}

bool HashTable::get(const std::string& key, std::string& out) const {
    const auto& bucket = buckets_[hash(key)];
    for (const auto& kv : bucket) {
        if (kv.first == key) { out = kv.second; return true; }
    }
    return false;
}

bool HashTable::del(const std::string& key) {
    auto& bucket = buckets_[hash(key)];
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if (it->first == key) { bucket.erase(it); --count_; return true; }
    }
    return false;
}

bool HashTable::exists(const std::string& key) const {
    std::string tmp;
    return get(key, tmp);
}