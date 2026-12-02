#ifndef REDIS_DATABASE_H
#define REDIS_DATABASE_H

#include <string>
#include <mutex>
#include <unordered_map>
#include <vector>

const std::string FILE_DATABSE = "dump.redis";

class Database {

    public:
        static Database& getInstance();

        // Persistence: Dump / load data from a file.
        bool dump(const std::string& filename);
        bool load(const std::string& filename);
        
    private:
        Database() = default;
        ~Database() = default;
        Database(const Database&) = delete;
        Database& operator=(const Database&) = delete;

        std::mutex db_mutex;
        std::unordered_map<std::string, std::string> kv_store;
        std::unordered_map<std::string, std::vector<std::string>> kv_list_store;
        std::unordered_map<std::string, std::unordered_map<std::string, std::string>> kv_hash_store;

};

#endif // REDIS_DATABASE_H