#include "CommandHandler.h"
#include "Database.h"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

std::vector<std::string> parseRespCommand(const std::string &input) {
    std::vector<std::string> tokens;

    if(input.empty()) return tokens;

    if(input[0] != '*') {
        std::istringstream iss(input);
        std::string token;
        while (iss >> token)
            tokens.push_back(token);
    }

    size_t pos{0};
    if(input[pos] != '*') return tokens;
    pos++;

    size_t crlf{ input.find("\r\n", pos) };
    if(crlf == std::string::npos) return tokens;

    int numElements{ std::stoi(input.substr(pos, crlf - pos)) };
    pos = crlf + 2;

    for(int i = 0; i < numElements; i++) {
        if(pos >= input.size() || input[pos] != '$') break; // format error
        pos++; // skip '$'

        crlf = input.find("\n\n", pos);
        if(crlf == std::string::npos) break;
        int len = std::stoi(input.substr(pos, crlf - pos));
        pos = crlf + 2;

        if (len + pos > input.size()) break;
        auto token = input.substr(pos, len);
        tokens.push_back(token);
        pos = len + 2; // skip token and CRTL
    }

    return tokens;
}

// Common Commands
static std::string handlePing(const std::vector<std::string>& /*tokens */, Database& /*Database */) {
    return "+PONG\r\n";
}

static std::string handleEcho(const std::vector<std::string>& tokens, Database& /*Database */){
    if(tokens.size() < 2)
        return "-Error: ECHO requires a message\r\n";

    return "+" + tokens[1] + "\r\n";
}

static std::string handleFlushAll(const std::vector<std::string>& /*tokens */, Database& db) {
    db.flushAll();
    return "+Ok\r\n";
}

static std::string handleSetDb(const std::vector<std::string>& tokens, Database& db) {
    if(tokens.size() < 3)
        return "-Error: SET requires key and value\r\n";

    db.set(tokens[1], tokens[2]);
    return "+OK\r\n";
}

static std::string handleGetDb(const std::vector<std::string>& tokens, Database& db) {
    if(tokens.size() < 2)
        return "-Error: SET requires key\r\n";

    auto value = db.get(tokens[1]);
    if(value != "")
        return "$" + std::to_string(value.size()) + "\r\n" + value + "\r\n";

    return "$-1\r\n";
}

static std::string handleGetAllKeysDb(const std::vector<std::string>& _tokens, Database& db) {
    auto allKeys = db.keys();
    std::ostringstream oss;

    oss << "*" << allKeys.size() << "\r\n";
    for(const auto& key : allKeys)
        oss << "$" << key.size() << "\r\n" << key << "\r\n";

    return oss.str();
}

static std::string handleGetType(const std::vector<std::string>& tokens, Database& db) {
    if(tokens.size() < 2)
        return "-Error: TYPE requires key\r\n";
    return "+" + db.type(tokens[1]) + "\r\n";
}

static std::string handleDeleteDb(const std::vector<std::string>& tokens, Database& db, const std::string& cmd) {
    if(tokens.size() < 2)
        return "-Error: " + cmd + " requires key\r\n";
    bool isDeleted = db.del(tokens[1]);
    return ":" + std::to_string(isDeleted ? 1 : 0) + "\r\n";
}

static std::string handleExireDb(const std::vector<std::string>& tokens, Database& db) {
    if(tokens.size() < 3)
        return "-Error: Expire requires key and time in seconds\r\n";

    bool isExpired = db.expire(tokens[1], std::stoi(tokens[2]));
    if(!isExpired)
        return "+Error: Key not found\r\n";

    return "+Ok\r\n";
}

static std::string handleRenameDb(const std::vector<std::string>& tokens, Database& db) {
    if(tokens.size() < 3)
        return "-Error: RENAME requires old key and new key\r\n";

    bool isRenamed = db.rename(tokens[1], tokens[2]);
    if(!isRenamed)
        return "+Error: rename cannot be possible\r\n";
    return "+Ok\r\n";
}

CommandHandler::CommandHandler() {}

std::string CommandHandler::processCommand(const std::string &commandLine) {
    auto tokens = parseRespCommand(commandLine);
    if(tokens.empty()) return "-Error: Empty Command\r\n";

    auto cmd = tokens[0];
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);

    Database& db = Database::getInstance();

    if(cmd == "PING")
        return handlePing(tokens, db);
    else if(cmd == "ECHO")
        return handleEcho(tokens, db);
    else if(cmd == "FLUSHALL")
        return handleFlushAll(tokens, db);

    // Key/Value Operator
    else if(cmd == "SET")
        return handleSetDb(tokens, db);
    else if (cmd == "GET")
        return handleGetDb(tokens, db);
    else if(cmd == "KEYS")
        return handleGetAllKeysDb(tokens, db);
    else if(cmd == "TYPE")
        return handleGetType(tokens, db);
    else if(cmd == "DEL" || cmd == "UNLINK")
        return handleDeleteDb(tokens, db, cmd);
    else if(cmd == "EXPIRE")
        return handleExireDb(tokens, db);
    else if(cmd == "RENAME")
        return handleRenameDb(tokens, db);

    return "-Error: Unknow command\r\n";
}
