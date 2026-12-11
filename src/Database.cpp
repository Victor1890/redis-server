#include "Database.h"
#include <chrono>
#include <fstream>
#include <ios>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <iostream>

Database& Database::getInstance() {
    static Database instance;
    return instance;
}

void Database::flushAll() {
    std::lock_guard<std::mutex> lock(db_mutex);
    kv_store.clear();
    kv_list_store.clear();
    kv_hash_store.clear();
}

void Database::set(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(db_mutex);
    kv_store[key] = value;
}

std::string& Database::get(const std::string& key) {
    std::lock_guard<std::mutex> lock(db_mutex);

    static std::string value = "";

    auto it = kv_store.find(key);
    if(it == kv_store.end())
        return value;

    value = it->second;
    return value;
}

std::vector<std::string> Database::keys() {
    std::lock_guard<std::mutex> lock(db_mutex);
    std::vector<std::string> result;

    for(const auto& pair : kv_store)
        result.push_back(pair.first);
    for(const auto& pair : kv_list_store)
        result.push_back(pair.first);
    for(const auto& pair : kv_hash_store)
        result.push_back(pair.first);

    return result;
}

std::string Database::type(const std::string& key) {
    std::lock_guard<std::mutex> lock(db_mutex);

    if(kv_store.find(key) != kv_store.end())
        return "string";
    if(kv_hash_store.find(key) != kv_hash_store.end())
        return "hash";
    if(kv_list_store.find(key) != kv_list_store.end())
        return "list";
    return "none";
}

bool Database::del(const std::string& key) {
    std::lock_guard<std::mutex> lock(db_mutex);
    bool erased = false;

    erased |= kv_store.erase(key) > 0;
    erased |= kv_hash_store.erase(key) > 0;
    erased |= kv_list_store.erase(key) > 0;

    return false;
}

bool Database::expire(const std::string& key, const int seconds) {
    std::lock_guard<std::mutex> lock(db_mutex);

    bool exist = kv_store.find(key) != kv_store.end() ||
                    kv_list_store.find(key) != kv_list_store.end() ||
                    kv_list_store.find(key) != kv_list_store.end();
    if(!exist)
        return false;

    expiry_map[key] = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    return true;
}

bool Database::rename(const std::string& oldKey, const std::string& newKey) {
    std::lock_guard<std::mutex> lock(db_mutex);
    bool found = false;

    auto itKv = kv_store.find(oldKey);
    if(itKv != kv_store.end()) {
        kv_store[newKey] = itKv->second;
        kv_store.erase(itKv);
        found = true;
    }

    auto itKvHash = kv_hash_store.find(oldKey);
    if(itKvHash != kv_hash_store.end()) {
        kv_hash_store[newKey] = itKvHash->second;
        kv_hash_store.erase(itKvHash);
        found = true;
    }

    auto itKvList = kv_list_store.find(oldKey);
    if(itKvList != kv_list_store.end()) {
        kv_list_store[newKey] = itKvList->second;
        kv_list_store.erase(itKvList);
        found = true;
    }

    auto itKvExpiry = expiry_map.find(oldKey);
    if(itKvExpiry != expiry_map.end()) {
        expiry_map[newKey] = itKvExpiry->second;
        expiry_map.erase(itKvExpiry);
        found = true;
    }

    return found;
}

bool Database::dump(const std::string& filename) {
     std::lock_guard<std::mutex> lock(db_mutex);
     std::ofstream ofs(filename, std::ios::binary);
     if(!ofs) return false;

    for(const auto& kv : kv_store) {
        ofs << "K " << kv.first << " " << kv.second << "\n";
    }

    for(const auto& kv : kv_list_store) {
        ofs << "L " << kv.first;

        for(const auto& item : kv.second)
            ofs << " " << item;
        ofs << "\n";
    }

    for(const auto& kv : kv_hash_store) {
        ofs << "H " << kv.first;

        for(const auto& field_val : kv.second)
            ofs << " " << field_val.first << ":" << field_val.second;
        ofs << "\n";
    }

    return true;
}

bool Database::load(const std::string& filename) {
    std::lock_guard<std::mutex> lock(db_mutex);

    std::ifstream ifs(filename, std::ios::binary);
    if(!ifs) {
        std::cout << "Error: ifstream\n\r";
        return false;
    }

    kv_store.clear();
    kv_list_store.clear();
    kv_hash_store.clear();

    std::string line;
    while (std::getline(ifs, line)) {
        std::istringstream iss(line);
        char type{};
        iss >> type;
        // if(type == 'K') {
        //     std::string key{}, value{};
        //     iss >> key >> value;
        //     kv_store[key] = value;
        // }
        switch (type) {
            case 'K': {
                std::cout << "Debug: " << type << "\n\r";
                std::string key{}, value{};
                iss >> key >> value;
                kv_store[key] = value;
                break;
            }
            case 'L': {
                std::string key{}, item{};
                std::vector<std::string> list;
                iss >> key;
                while (iss >> item)
                    list.push_back(item);
                kv_list_store[key] = list;
                break;
            }
            case 'H': {
                std::string key{}, pair{};
                std::unordered_map<std::string, std::string> hash;

                iss >> key;
                while (iss >> pair) {
                    auto pos = pair.find(":");
                    if(pos != std::string::npos) {
                        auto field = pair.substr(0, pos);
                        auto value = pair.substr(pos + 1);
                        hash[field] = value;
                    }
                }

                kv_hash_store[key] = hash;
                break;
            }
        }
    }

    return true;
}
