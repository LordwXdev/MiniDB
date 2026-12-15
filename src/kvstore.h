#pragma once
#include <optional>
#include <string>
#include <unordered_map>
#include<vector>

class KVStore {
public:
    void set(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key) const;
    bool del(const std::string& key);\
    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);
    bool exists(const std::string& key) const;
    std::vector<std::string> keys() const;
    std::size_t size() const;

private:
    std::unordered_map<std::string, std::string> data_;
};