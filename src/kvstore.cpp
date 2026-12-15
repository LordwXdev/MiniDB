#include "kvstore.h"

#include <algorithm>
#include <cstdio>

// Turns "name" into "4 name" so spaces in data can't confuse the reader.
static std::string encode(const std::string& s) {
    return std::to_string(s.size()) + " " + s;
}

// Reads one "<length> <text>" piece. Returns false if the file is cut off.
static bool readPiece(std::istream& in, std::string& out) {
    std::size_t len;
    if (!(in >> len)) return false;
    in.get();                       // skip the space
    out.assign(len, '\0');
    in.read(&out[0], len);
    return static_cast<bool>(in);
}


bool KVStore::open(const std::string& dbPath, const std::string& walPath) {
    dbPath_ = dbPath;
    walPath_ = walPath;
    if (!loadSnapshot()) return false;
    replayWal();
    
    return checkpoint();
}

bool KVStore::loadSnapshot() {
    std::ifstream in(dbPath_, std::ios::binary);
    if (!in) return true;          

    std::string key, value;
    while (in >> std::ws && in.peek() != EOF) {
        if (!readPiece(in, key) || !readPiece(in, value)) return false;
        data_[key] = value;
    }
    return true;
}

void KVStore::replayWal() {
    std::ifstream in(walPath_, std::ios::binary);
    if (!in) return;               

    char op;
    std::string key, value;
    while (in >> op) {
        if (op == 'S') {
            if (!readPiece(in, key) || !readPiece(in, value)) break;
            data_[key] = value;
        } else if (op == 'D') {
            if (!readPiece(in, key)) break;
            data_.erase(key);
        } else {
            break;                  
        }
    }
}


bool KVStore::set(const std::string& key, const std::string& value) {
    // Log FIRST, then change memory. If logging fails, change nothing.
    if (!appendToWal("S " + encode(key) + " " + encode(value) + "\n")) return false;
    data_[key] = value;
    return true;
}

bool KVStore::del(const std::string& key) {
    if (data_.count(key) == 0) return false;
    if (!appendToWal("D " + encode(key) + "\n")) return false;
    data_.erase(key);
    return true;
}

std::optional<std::string> KVStore::get(const std::string& key) const {
    auto it = data_.find(key);
    if (it == data_.end()) return std::nullopt;
    return it->second;
}

bool KVStore::exists(const std::string& key) const {
    return data_.count(key) > 0;
}

std::vector<std::string> KVStore::keys() const {
    std::vector<std::string> result;
    for (const auto& [key, value] : data_) result.push_back(key);
    std::sort(result.begin(), result.end());
    return result;
}

std::size_t KVStore::size() const {
    return data_.size();
}

// ---------- saving ----------

bool KVStore::appendToWal(const std::string& record) {
    wal_ << record;
    wal_.flush();                   // push it to the OS right now
    return static_cast<bool>(wal_);
}

bool KVStore::saveSnapshot() const {
    std::string tmpPath = dbPath_ + ".tmp";
    std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    for (const auto& [key, value] : data_) {
        out << encode(key) << " " << encode(value) << "\n";
    }
    out.close();
    if (!out) return false;
    return std::rename(tmpPath.c_str(), dbPath_.c_str()) == 0;
}

bool KVStore::resetWal() {
    if (wal_.is_open()) wal_.close();
    wal_.clear();
    wal_.open(walPath_, std::ios::binary | std::ios::trunc);
    return static_cast<bool>(wal_);
}

bool KVStore::checkpoint() {
    
    if (!saveSnapshot()) return false;
    return resetWal();
}