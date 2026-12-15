#include "kvstore.h"
#include<cstdio>
#include<fstream>
#include<algorithm>


void KVStore::set(const std::string& key, const std::string& value) {
    data_[key] = value;
}

std::optional<std::string> KVStore::get(const std::string& key) const {
    auto it = data_.find(key);
    if (it == data_.end()) return std::nullopt;   // key not found
    return it->second;
}

bool KVStore::del(const std::string& key) {
    return data_.erase(key) > 0;   // true if something was deleted
}
bool KVStore::saveToFile(const std::string& path) const {
    std::string tmpPath = path + ".tmp";
    std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    for (const auto& [key, value] : data_) {
        out << key.size() << ' ' << key << ' '
            << value.size() << ' ' << value << '\n';
    }
    out.close();
    if (!out) return false;

    return std::rename(tmpPath.c_str(), path.c_str()) == 0;
}

bool KVStore::loadFromFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return true;   // no file yet: first run, start empty

    std::size_t keyLen, valueLen;
    while (in >> keyLen) {
        in.get();                              // skip the space
        std::string key(keyLen, '\0');
        in.read(&key[0], keyLen);

        if (!(in >> valueLen)) return false;   // file is broken
        in.get();                              // skip the space
        std::string value(valueLen, '\0');
        in.read(&value[0], valueLen);
        if (!in) return false;

        data_[key] = value;
    }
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
    std::sort(result.begin(), result.end());   // nice A-Z order
    return result;
}

std::size_t KVStore::size() const {
    return data_.size();
}