#include "kvstore.h"

#include <algorithm>
#include <cstdio>
#include <fstream>

//helpers

// Turns "name" into "4 name" so spaces in data can't confuse the reader.
static std::string encode(const std::string& s) {
    return std::to_string(s.size()) + " " + s;
}

// Reads one "4 name" piece back. Returns false if the file is cut off.
static bool readPiece(std::istream& in, std::string& out) {
    std::size_t len;
    if (!(in >> len)) return false;
    in.get();                       // skip the space
    out.assign(len, '\0');
    in.read(&out[0], len);
    return static_cast<bool>(in);
}



bool KVStore::set(const std::string& key, const std::string& value) {
    // Log FIRST, then change memory
    if (!appendToWal("S " + encode(key) + " " + encode(value) + "\n")) return false;
    data_[key] = value;
    return true;
}

std::optional<std::string> KVStore::get(const std::string& key) const {
    auto it = data_.find(key);
    if (it == data_.end()) return std::nullopt;
    return it->second;
}

bool KVStore::del(const std::string& key) {
    if (data_.count(key) == 0) return false;
    if (!appendToWal("D " + encode(key) + "\n")) return false;
    data_.erase(key);
    return true;
}

bool KVStore::exists(const std::string& key) const {
    return data_.count(key) > 0;
}

std::vector<std::string> KVStore::keys() const {
    std::vector<std::string> result;
    for (const auto& [key, value] : data_) {
        result.push_back(key);
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::size_t KVStore::size() const {
    return data_.size();
}


bool KVStore::saveToFile(const std::string& path) const {
    std::string tmpPath = path + ".tmp";
    std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    for (const auto& [key, value] : data_) {
        out << encode(key) << ' ' << encode(value) << '\n';
    }
    out.close();
    if (!out) return false;

    return std::rename(tmpPath.c_str(), path.c_str()) == 0;
}

bool KVStore::loadFromFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return true;           // no file yet: first run, start empty

    std::string key, value;
    while (in >> std::ws && in.peek() != EOF) {
        if (!readPiece(in, key) || !readPiece(in, value)) return false;
        data_[key] = value;
    }
    return true;
}


bool KVStore::openLog(const std::string& walPath) {
    walPath_ = walPath;
    wal_.open(walPath, std::ios::binary | std::ios::app);   // app = add to the end
    return static_cast<bool>(wal_);
}

bool KVStore::appendToWal(const std::string& record) {
    wal_ << record;
    wal_.flush(); // push it out right now
    return static_cast<bool>(wal_);
}

void KVStore::replayLog(const std::string& walPath) {
    std::ifstream in(walPath, std::ios::binary);
    if (!in) return;// no log: nothing to replay

    char op;
    std::string key, value;
    while (in >> op) {
        if (op == 'S') {
            if (!readPiece(in, key) || !readPiece(in, value)) break;
            data_[key] = value;     // NOT set(): we don't want to log it again
        } else if (op == 'D') {
            if (!readPiece(in, key)) break;
            data_.erase(key);
        } else {
            break;// broken line: stop at the last good one
        }
    }
}

bool KVStore::checkpoint(const std::string& dbPath) {
    // Save the snapshot FIRST. Only empty the log once it's safe on disk.
    if (!saveToFile(dbPath)) return false;
    wal_.close();
    wal_.clear();
    wal_.open(walPath_, std::ios::binary | std::ios::trunc);   // trunc = empty it
    return static_cast<bool>(wal_);
}