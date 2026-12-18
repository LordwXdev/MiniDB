#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "kvstore.h"

const std::string DB_FILE = "minidb.db";
const std::string WAL_FILE = "minidb.wal";

std::vector<std::string> split(const std::string& line) {
    std::istringstream stream(line);
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) words.push_back(word);
    return words;
}

std::string toUpper(std::string s) {
    for (char& c : s) c = std::toupper(static_cast<unsigned char>(c));
    return s;
}

void printHelp() {
    std::cout << "Commands:\n"
              << "  SET <key> <value>   store a value\n"
              << "  GET <key>           read a value\n"
              << "  DEL <key>           delete a key\n"
              << "  EXISTS <key>        1 if the key exists, else 0\n"
              << "  KEYS                list all keys\n"
              << "  COUNT               number of keys\n"
              << "  SAVE                save a snapshot now\n"
              << "  HELP                show this help\n"
              << "  EXIT                save and quit\n";
}

void saveAndQuit(KVStore& db) {
    if (db.checkpoint(DB_FILE)) std::cout << "saved. bye\n";
    else std::cout << "ERR could not save\n";
}

int main() {
    KVStore db;

    // Startup: load snapshot -> replay log -> fresh snapshot + empty log
    if (!db.loadFromFile(DB_FILE)) {
        std::cout << "ERR " << DB_FILE << " is broken, starting empty\n";
    }
    db.replayLog(WAL_FILE);
    if (!db.openLog(WAL_FILE) || !db.checkpoint(DB_FILE)) {
        std::cout << "ERR could not open database files\n";
        return 1;
    }

    std::string line;
    std::cout << "minidb v0.3 (" << db.size() << " keys loaded)\n";

    while (true) {
        std::cout << "minidb> " << std::flush;
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            saveAndQuit(db);
            break;
        }

        auto words = split(line);
        if (words.empty()) continue;
        std::string cmd = toUpper(words[0]);

        if (cmd == "EXIT") {
            saveAndQuit(db);
            break;
        } else if (cmd == "SET" && words.size() == 3) {
            std::cout << (db.set(words[1], words[2]) ? "OK" : "ERR could not write log") << "\n";
        } else if (cmd == "GET" && words.size() == 2) {
            auto value = db.get(words[1]);
            std::cout << (value ? *value : "(nil)") << "\n";
        } else if (cmd == "DEL" && words.size() == 2) {
            std::cout << (db.del(words[1]) ? "1" : "0") << "\n";
        } else if (cmd == "EXISTS" && words.size() == 2) {
            std::cout << (db.exists(words[1]) ? "1" : "0") << "\n";
        } else if (cmd == "KEYS" && words.size() == 1) {
            for (const auto& key : db.keys()) std::cout << key << "\n";
        } else if (cmd == "COUNT" && words.size() == 1) {
            std::cout << db.size() << "\n";
        } else if (cmd == "SAVE" && words.size() == 1) {
            std::cout << (db.checkpoint(DB_FILE) ? "OK" : "ERR could not save") << "\n";
        } else if (cmd == "HELP") {
            printHelp();
        } else {
            std::cout << "ERR unknown command or wrong number of arguments\n";
        }
    }
    return 0;
}