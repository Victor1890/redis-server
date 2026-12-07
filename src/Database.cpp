#include "Database.h"
#include <fstream>
#include <ios>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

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

std::string& Database::get(const std::string& key) {
    std::lock_guard<std::mutex> lock(db_mutex);

    static std::string value = "";

    auto it = kv_store.find(key);
    if(it == kv_store.end())
        return value;

    value = it->second;
    return value;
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
    if(!ifs) return false;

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
