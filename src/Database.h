#ifndef REDIS_DATABASE_H
#define REDIS_DATABASE_H

#include <string>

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
};

#endif // REDIS_DATABASE_H