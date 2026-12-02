#include "Database.h"

Database& Database::getInstance() {
    static Database instance;
    return instance;
}

bool Database::dump(const std::string& filename) {
    return true;
}

bool Database::load(const std::string& filename) {
    return true;
}