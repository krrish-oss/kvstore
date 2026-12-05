#include <iostream>
#include <sstream>
#include "hashtable.h"

const std::string DB_FILE = "data.db";

int main() {
    HashTable db;
    if (db.load(DB_FILE)) {
        std::cout << "Loaded " << db.size() << " keys from " << DB_FILE << "\n";
    }

    auto prompt = [&]() {
        std::cout << (db.inTransaction() ? "kvstore(tx)> " : "kvstore> ");
    };

    std::string line;
    prompt();
    while (std::getline(std::cin, line)) {
        std::istringstream iss(line);
        std::string cmd, key, value;
        iss >> cmd;
        for (auto& c : cmd) c = toupper(c);

        if (cmd == "SET") {
            iss >> key;
            std::getline(iss >> std::ws, value);
            if (key.empty() || value.empty()) std::cout << "Usage: SET key value\n";
            else { db.set(key, value); std::cout << "OK\n"; }
        } else if (cmd == "GET") {
            iss >> key;
            std::string out;
            if (db.get(key, out)) std::cout << out << "\n";
            else std::cout << "(nil)\n";
        } else if (cmd == "DEL") {
            iss >> key;
            std::cout << (db.del(key) ? "1" : "0") << "\n";
        } else if (cmd == "EXISTS") {
            iss >> key;
            std::cout << (db.exists(key) ? "1" : "0") << "\n";
        } else if (cmd == "EXPIRE") {
            long long secs = 0;
            iss >> key >> secs;
            if (key.empty() || iss.fail()) std::cout << "Usage: EXPIRE key seconds\n";
            else std::cout << (db.expire(key, secs) ? "1" : "0") << "\n";
        } else if (cmd == "TTL") {
            iss >> key;
            std::cout << db.ttl(key) << "\n";
        } else if (cmd == "STATS") {
            db.purgeExpired();
            std::cout << "keys=" << db.size() << " capacity=" << db.capacity() << "\n";
        } else if (cmd == "BEGIN") {
            if (db.begin()) std::cout << "OK\n";
            else std::cout << "Error: already in a transaction\n";
        } else if (cmd == "COMMIT") {
            if (db.commit()) std::cout << "OK\n";
            else std::cout << "Error: no transaction in progress\n";
        } else if (cmd == "ROLLBACK") {
            if (db.rollback()) std::cout << "OK\n";
            else std::cout << "Error: no transaction in progress\n";
        } else if (cmd == "SAVE") {
            if (db.inTransaction()) std::cout << "Error: COMMIT or ROLLBACK first\n";
            else if (db.save(DB_FILE)) std::cout << "OK\n";
            else std::cout << "Error: could not save\n";
        } else if (cmd == "LOAD") {
            if (db.inTransaction()) std::cout << "Error: COMMIT or ROLLBACK first\n";
            else if (db.load(DB_FILE)) std::cout << "OK\n";
            else std::cout << "Error: could not load\n";
        } else if (cmd == "EXIT" || cmd == "QUIT") {
            if (db.inTransaction()) {
                db.rollback();
                std::cout << "Open transaction rolled back\n";
            }
            break;
        } else if (!cmd.empty()) {
            std::cout << "Unknown command\n";
        }
        prompt();
    }
    return 0;
}