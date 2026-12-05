#include "hashtable.h"
#include <fstream>
#include <chrono>

HashTable::HashTable(size_t capacity) : buckets_(capacity) {}

long long HashTable::nowSec() {
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

bool HashTable::isExpired(const Entry& e) {
    return e.expireAt != 0 && e.expireAt <= nowSec();
}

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
        for (auto& e : bucket) {
            size_t idx = rawhash(e.key) % newCap;
            newBuckets[idx].push_back(e);
        }
    }

    buckets_ = std::move(newBuckets);
}

// Finds a live entry. If the entry exists but has expired, it is deleted
// and nullptr is returned, so expired keys behave like missing keys.
HashTable::Entry* HashTable::find(const std::string& key) {
    auto& bucket = buckets_[rawhash(key) % buckets_.size()];
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if (it->key == key) {
            if (isExpired(*it)) {
                bucket.erase(it);
                --count_;
                return nullptr;
            }
            return &(*it);
        }
    }
    return nullptr;
}

// Inside a transaction, remember what this key looked like before it changes.
void HashTable::record(const std::string& key) {
    if (!inTx_) return;
    Undo u;
    u.key = key;
    if (Entry* e = find(key)) {
        u.existed = true;
        u.value = e->value;
        u.expireAt = e->expireAt;
    }
    undoLog_.push_back(std::move(u));
}

void HashTable::put(const std::string& key, const std::string& value, long long expireAt) {
    record(key);
    if (Entry* e = find(key)) {
        e->value = value;
        e->expireAt = expireAt;
        return;
    }
    if (count_ + 1 > buckets_.size() * 0.75) resize();
    buckets_[rawhash(key) % buckets_.size()].push_back(Entry{key, value, expireAt});
    ++count_;
}

void HashTable::set(const std::string& key, const std::string& value) {
    put(key, value, 0);   // a plain SET clears any old expiry
}

bool HashTable::get(const std::string& key, std::string& out) {
    Entry* e = find(key);
    if (!e) return false;
    out = e->value;
    return true;
}

bool HashTable::del(const std::string& key) {
    record(key);
    auto& bucket = buckets_[rawhash(key) % buckets_.size()];
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if (it->key == key) {
            bool wasLive = !isExpired(*it);
            bucket.erase(it);
            --count_;
            return wasLive;
        }
    }
    return false;
}

bool HashTable::exists(const std::string& key) {
    return find(key) != nullptr;
}

bool HashTable::expire(const std::string& key, long long seconds) {
    Entry* e = find(key);
    if (!e) return false;
    record(key);
    if (seconds <= 0) {       // zero or negative: delete right away
        del(key);
        return true;
    }
    e->expireAt = nowSec() + seconds;
    return true;
}

// -2 = key does not exist, -1 = key has no expiry, otherwise seconds left
long long HashTable::ttl(const std::string& key) {
    Entry* e = find(key);
    if (!e) return -2;
    if (e->expireAt == 0) return -1;
    return e->expireAt - nowSec();
}

void HashTable::purgeExpired() {
    for (auto& bucket : buckets_) {
        for (auto it = bucket.begin(); it != bucket.end(); ) {
            if (isExpired(*it)) {
                it = bucket.erase(it);
                --count_;
            } else {
                ++it;
            }
        }
    }
}

bool HashTable::begin() {
    if (inTx_) return false;          // no nested transactions
    inTx_ = true;
    undoLog_.clear();
    return true;
}

bool HashTable::commit() {
    if (!inTx_) return false;
    inTx_ = false;                    // changes are already in the table
    undoLog_.clear();
    return true;
}

bool HashTable::rollback() {
    if (!inTx_) return false;
    inTx_ = false;                    // so the undo steps below are not logged again
    for (auto it = undoLog_.rbegin(); it != undoLog_.rend(); ++it) {
        if (it->existed) put(it->key, it->value, it->expireAt);
        else del(it->key);
    }
    undoLog_.clear();
    return true;
}

// Each entry is written as:  expireAt keyLength valueLength keyvalue\n
bool HashTable::save(const std::string& filename) const {
    std::ofstream out(filename, std::ios::binary);
    if (!out) return false;
    for (const auto& bucket : buckets_) {
        for (const auto& e : bucket) {
            if (isExpired(e)) continue;     // don't save dead keys
            out << e.expireAt << ' ' << e.key.size() << ' ' << e.value.size() << ' '
                << e.key << e.value << '\n';
        }
    }
    return out.good();
}

bool HashTable::load(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);
    if (!in) return false;

    long long expireAt;
    size_t klen, vlen;
    while (in >> expireAt >> klen >> vlen) {
        in.ignore(1);                       // the space after the lengths
        std::string key(klen, '\0');
        std::string value(vlen, '\0');
        in.read(&key[0], klen);
        in.read(&value[0], vlen);
        if (!in) return false;              // file was cut short or damaged
        if (expireAt == 0 || expireAt > nowSec()) {
            put(key, value, expireAt);      // skip entries that already expired
        }
        in.ignore(1);                       // the newline
    }
    return true;
}