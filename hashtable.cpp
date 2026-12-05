#include "hashtable.h"

HashTable::HashTable(size_t capacity) : buckets_(capacity) {}

size_t HashTable::rawhash(const std::string& key) const {
    // djb2 - returns the raw number, no % here
    size_t h = 5381;
    for (unsigned char c : key) h = h * 33 + c;
    return h;
}

void HashTable::resize() {
    size_t newCap = buckets_.size() * 2;
    std::vector<Bucket> newBuckets(newCap);

    for (auto& bucket : buckets_) {
        for (auto& kv : bucket) {
            size_t idx = rawhash(kv.first) % newCap;
            newBuckets[idx].push_back(kv);
        }
    }

    buckets_ = std::move(newBuckets);
}

void HashTable::set(const std::string& key, const std::string& value) {
    // 1. if the key already exists, just update it
    auto& existing = buckets_[rawhash(key) % buckets_.size()];
    for (auto& kv : existing) {
        if (kv.first == key) { kv.second = value; return; }
    }

    // 2. new key: grow the table first if it would get too full
    if (count_ + 1 > buckets_.size() * 0.75) resize();

    // 3. insert (recompute the bucket, since the size may have changed)
    auto& bucket = buckets_[rawhash(key) % buckets_.size()];
    bucket.emplace_back(key, value);
    ++count_;
}

bool HashTable::get(const std::string& key, std::string& out) const {
    const auto& bucket = buckets_[rawhash(key) % buckets_.size()];
    for (const auto& kv : bucket) {
        if (kv.first == key) { out = kv.second; return true; }
    }
    return false;
}

bool HashTable::del(const std::string& key) {
    auto& bucket = buckets_[rawhash(key) % buckets_.size()];
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if (it->first == key) { bucket.erase(it); --count_; return true; }
    }
    return false;
}

bool HashTable::exists(const std::string& key) const {
    std::string tmp;
    return get(key, tmp);
}