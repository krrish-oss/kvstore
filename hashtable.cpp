#include "hashtable.h"
#include <fstream>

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
    auto& existing = buckets_[rawhash(key) % buckets_.size()];
    for (auto& kv : existing) {
        if (kv.first == key) { kv.second = value; return; }
    }

    if (count_ + 1 > buckets_.size() * 0.75) resize();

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

// Each entry is written as:  keyLength valueLength keyvalue\n
bool HashTable::save(const std::string& filename) const {
    std::ofstream out(filename, std::ios::binary);
    if (!out) return false;
    for (const auto& bucket : buckets_) {
        for (const auto& kv : bucket) {
            out << kv.first.size() << ' ' << kv.second.size() << ' '
                << kv.first << kv.second << '\n';
        }
    }
    return out.good();
}

// Reads the file and adds every entry to the table.
// Keys that already exist are overwritten with the saved value.
bool HashTable::load(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);
    if (!in) return false;

    size_t klen, vlen;
    while (in >> klen >> vlen) {
        in.ignore(1);                       // the space after the lengths
        std::string key(klen, '\0');
        std::string value(vlen, '\0');
        in.read(&key[0], klen);
        in.read(&value[0], vlen);
        if (!in) return false;              // file was cut short or damaged
        set(key, value);
        in.ignore(1);                       // the newline
    }
    return true;
}