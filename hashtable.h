#pragma once
#include <string>
#include <vector>
#include <list>
#include <utility>

class HashTable {
public:
    explicit HashTable(size_t capacity = 16);
    void set(const std::string& key, const std::string& value);
    bool get(const std::string& key, std::string& out) const;
    bool del(const std::string& key);
    bool exists(const std::string& key) const;
    size_t size() const { return count_; }
    size_t capacity() const { return buckets_.size(); }

    bool save(const std::string& filename) const;
    bool load(const std::string& filename);

private:
    using Bucket = std::list<std::pair<std::string, std::string>>;
    std::vector<Bucket> buckets_;
    size_t count_ = 0;

    size_t rawhash(const std::string& key) const;
    void resize();
};