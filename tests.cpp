#include <iostream>
#include <sstream>
#include <string>
#include <chrono>
#include <cstdio>
#include "hashtable.h"

static int passed = 0;
static int failed = 0;

#define CHECK(cond) do { \
    if (cond) { ++passed; } \
    else { ++failed; std::cout << "    FAILED at line " << __LINE__ << ": " #cond << "\n"; } \
} while (0)

static std::string num(int n) {
    std::ostringstream ss;
    ss << n;
    return ss.str();
}

// waits without needing <thread>
static void waitMs(int ms) {
    auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    while (std::chrono::steady_clock::now() < end) {}
}

static void run(const std::string& name, void (*fn)()) {
    int before = failed;
    fn();
    std::cout << (failed == before ? "[PASS] " : "[FAIL] ") << name << "\n";
}

// ---------- basic operations ----------

void testBasic() {
    HashTable db;
    std::string out;
    db.set("a", "1");
    CHECK(db.get("a", out));
    CHECK(out == "1");
    CHECK(db.exists("a"));
    CHECK(!db.exists("b"));
    CHECK(!db.get("b", out));
    CHECK(db.size() == 1);
    CHECK(db.del("a"));
    CHECK(!db.del("a"));
    CHECK(db.size() == 0);
}

void testOverwrite() {
    HashTable db;
    std::string out;
    db.set("a", "1");
    db.set("a", "2");
    CHECK(db.get("a", out));
    CHECK(out == "2");
    CHECK(db.size() == 1);
}

void testValuesWithSpaces() {
    HashTable db;
    std::string out;
    db.set("msg", "hello big world");
    CHECK(db.get("msg", out));
    CHECK(out == "hello big world");
}

// ---------- resizing ----------

void testResizeKeepsAllKeys() {
    HashTable db(2);
    for (int i = 0; i < 1000; ++i) {
        db.set("key" + num(i), "val" + num(i));
    }
    CHECK(db.size() == 1000);
    CHECK(db.capacity() > 2);
    CHECK(db.size() <= db.capacity() * 0.75);

    bool allFound = true;
    for (int i = 0; i < 1000; ++i) {
        std::string out;
        if (!db.get("key" + num(i), out) || out != "val" + num(i)) allFound = false;
    }
    CHECK(allFound);
}

// ---------- expiry ----------

void testExpireAndTtl() {
    HashTable db;
    db.set("x", "v");
    CHECK(db.ttl("x") == -1);       // no expiry
    CHECK(db.ttl("nope") == -2);    // missing key
    CHECK(db.expire("x", 100));
    long long t = db.ttl("x");
    CHECK(t > 0 && t <= 100);
    CHECK(!db.expire("nope", 10));

    db.set("x", "new");             // a plain SET clears the expiry
    CHECK(db.ttl("x") == -1);

    CHECK(db.expire("x", 0));       // zero seconds deletes right away
    CHECK(!db.exists("x"));
}

void testExpiredKeyDisappears() {
    HashTable db;
    std::string out;
    db.set("keep", "1");
    db.set("temp", "2");
    CHECK(db.expire("temp", 1));
    waitMs(2100);                   // takes about two seconds
    CHECK(!db.get("temp", out));
    CHECK(db.ttl("temp") == -2);
    db.purgeExpired();
    CHECK(db.size() == 1);
    CHECK(db.get("keep", out));
}

// ---------- persistence ----------

void testSaveAndLoad() {
    const std::string file = "test_data.db";
    HashTable a;
    a.set("name", "Krrish");
    a.set("msg", "hello world");
    a.set("t", "temp");
    a.expire("t", 100);
    CHECK(a.save(file));

    HashTable b;
    std::string out;
    CHECK(b.load(file));
    CHECK(b.size() == 3);
    CHECK(b.get("name", out));
    CHECK(out == "Krrish");
    CHECK(b.get("msg", out));
    CHECK(out == "hello world");
    CHECK(b.ttl("name") == -1);
    long long t = b.ttl("t");
    CHECK(t > 0 && t <= 100);       // expiry survived the save and load
    std::remove(file.c_str());

    CHECK(!b.load("this_file_does_not_exist.db"));
}

// ---------- transactions ----------

void testRollbackUndoesEverything() {
    HashTable db;
    std::string out;
    db.set("a", "1");
    db.set("b", "2");
    CHECK(db.begin());
    CHECK(db.inTransaction());
    db.set("a", "100");
    db.del("b");
    db.set("c", "3");
    CHECK(db.get("a", out));
    CHECK(out == "100");
    CHECK(!db.exists("b"));
    CHECK(db.exists("c"));
    CHECK(db.rollback());
    CHECK(!db.inTransaction());
    CHECK(db.get("a", out));
    CHECK(out == "1");
    CHECK(db.get("b", out));
    CHECK(out == "2");
    CHECK(!db.exists("c"));
    CHECK(db.size() == 2);
}

void testCommitKeepsChanges() {
    HashTable db;
    std::string out;
    CHECK(db.begin());
    db.set("a", "1");
    CHECK(db.commit());
    CHECK(!db.inTransaction());
    CHECK(db.get("a", out));
    CHECK(out == "1");
}

void testRollbackSameKeyTwice() {
    HashTable db;
    std::string out;
    db.set("a", "1");
    db.begin();
    db.set("a", "2");
    db.set("a", "3");
    db.rollback();
    CHECK(db.get("a", out));
    CHECK(out == "1");              // proves the log is replayed in reverse
}

void testRollbackDeleteThenSet() {
    HashTable db;
    std::string out;
    db.set("a", "1");
    db.begin();
    db.del("a");
    db.set("a", "9");
    db.rollback();
    CHECK(db.get("a", out));
    CHECK(out == "1");
}

void testRollbackExpiry() {
    HashTable db;
    db.set("e", "1");
    db.begin();
    db.expire("e", 100);
    CHECK(db.ttl("e") > 0);
    db.rollback();
    CHECK(db.ttl("e") == -1);

    db.begin();
    db.expire("e", 0);              // deletes the key
    CHECK(!db.exists("e"));
    db.rollback();
    CHECK(db.exists("e"));
}

void testTransactionErrors() {
    HashTable db;
    CHECK(!db.commit());            // nothing to commit
    CHECK(!db.rollback());          // nothing to roll back
    CHECK(db.begin());
    CHECK(!db.begin());             // no nested transactions
    CHECK(db.rollback());
}

int main() {
    std::cout << "Running kvstore tests...\n\n";

    run("basic set/get/del/exists", testBasic);
    run("overwrite existing key", testOverwrite);
    run("values with spaces", testValuesWithSpaces);
    run("resize keeps all keys", testResizeKeepsAllKeys);
    run("expire and ttl", testExpireAndTtl);
    run("expired key disappears (waits 2s)", testExpiredKeyDisappears);
    run("save and load", testSaveAndLoad);
    run("rollback undoes everything", testRollbackUndoesEverything);
    run("commit keeps changes", testCommitKeepsChanges);
    run("rollback same key twice", testRollbackSameKeyTwice);
    run("rollback delete then set", testRollbackDeleteThenSet);
    run("rollback expiry", testRollbackExpiry);
    run("transaction error cases", testTransactionErrors);

    std::cout << "\n" << passed << " checks passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}