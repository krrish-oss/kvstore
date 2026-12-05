#include <iostream>
#include <sstream>
#include "hashtable.h"

int main() {
    HashTable db;
    std::string line;
    std::cout << "kvstore> ";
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
        } else if (cmd == "STATS") {
            std::cout << "keys=" << db.size() << " capacity=" << db.capacity() << "\n";
        } else if (cmd == "EXIT" || cmd == "QUIT") {
            break;
        } else if (!cmd.empty()) {
            std::cout << "Unknown command\n";
        }
        std::cout << "kvstore> ";
    }
    return 0;
}