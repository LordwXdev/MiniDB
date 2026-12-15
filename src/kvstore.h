#pragma once
#include <fstream>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class KVStore {
public:
    // Load snapshot, replay WAL, and get ready to log new changes.
    bool open(const std::string& dbPath, const std::string& walPath);

    bool set(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key) const;
    bool del(const std::string& key);
    bool exists(const std::string& key) const;
    std::vector<std::string> keys() const;
    std::size_t size() const;

    // Save a full snapshot and empty the WAL.
    bool checkpoint();

private:
    bool loadSnapshot();
    void replayWal();
    bool saveSnapshot() const;
    bool resetWal();
    bool appendToWal(const std::string& record);

    std::unordered_map<std::string, std::string> data_;
    std::string dbPath_;
    std::string walPath_;
    std::ofstream wal_;
};