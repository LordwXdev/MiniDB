#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include "kvstore.h"

const std::string DB_FILE = "minidb.db";

void saveAndQuit(const KVStore& db) {
    if (db.saveToFile(DB_FILE)) std::cout << "saved. bye\n";
    else std::cout << "ERR could not save to " << DB_FILE << "\n";
}

std::vector<std::string> split(const std::string& line)
{
    std::istringstream stream(line);
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) words.push_back(word);
    return words;
}

std::string toUpper(std::string s)
{
    for (char& c : s) c = std::toupper(static_cast<unsigned char>(c));
    return s;
}
int main() {
    KVStore db;
    if (!db.loadFromFile(DB_FILE)) 
    {
        std::cout << "ERR " << DB_FILE << " is broken, starting empty\n";
    }
    std::string line;
    std::cout << "minidb v0.1\n";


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
            std::cout << "bye\n";
            saveAndQuit(db);
            break;
        } else if (cmd == "SET" && words.size() == 3)
        {
            db.set(words[1], words[2]);
            std::cout<< "OK\n" ;
        } else if (cmd == "GET" && words.size() == 2)
        {
            auto value = db.get(words[1]);
           std::cout << (value ? *value : "(nil)") << "\n";
        } else if (cmd == "DEL" && words.size() == 2) {
            std::cout << (db.del(words[1]) ? "1" : "0") << "\n";
        } else {
            std::cout << "ERR unknown command or wrong number of arguments\n";
        }
    }
    return 0;
}