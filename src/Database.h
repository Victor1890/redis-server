#ifndef REDIS_DATABASE_H
#define REDIS_DATABASE_H

#include <chrono>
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
        void flushAll();

        // K/V Operator
        void set(const std::string& key, const std::string& value);
        bool get(const std::string& key, const std::string& value);
        std::vector<std::string> keys();
        std::string type(const std::string& key);
        bool del(const std::string& key);

        // Expire
        bool expire(const std::string& key, const std::string& seconds);

        // Rename
        bool rename(const std::string& oldKey, const std::string& newKey);

    private:
        Database() = default;
        ~Database() = default;
        Database(const Database&) = delete;
        Database& operator=(const Database&) = delete;

        std::mutex db_mutex;
        std::unordered_map<std::string, std::string> kv_store;
        std::unordered_map<std::string, std::vector<std::string>> kv_list_store;
        std::unordered_map<std::string, std::unordered_map<std::string, std::string>> kv_hash_store;

        std::unordered_map<std::string, std::chrono::steady_clock::time_point> expiry_map;

};

#endif // REDIS_DATABASE_H
