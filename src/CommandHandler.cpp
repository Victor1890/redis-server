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

CommandHandler::CommandHandler() {}

std::string CommandHandler::processCommand(const std::string &commandLine) {
    auto tokens = parseRespCommand(commandLine);
    if(tokens.empty()) return "-Error: Empty Command\r\n";

    // for(auto& t : tokens){
    //     std::cout << t << "\n";
    // }

    auto cmd = tokens[0];
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);
    std::ostringstream response;

    Database& db = Database::getInstance();

    // switch (cmd) {
    //     case "PING":
    //         response << "+PONG\r\n";
    //     break;
    //     default:
    //         response << "-Error: Unknow command\r\n";
    //     break;
    // }
    if(cmd == "PING") {
        response << "+PONG\r\n";
    }
    else if(cmd == "ECHO") {
        if(tokens.size() < 2)
            response << "-Error: ECHO requires a message\n";
        else
            response << "+" << tokens[1] << "\r\n";
    }
    else if(cmd == "FLUSHALL") {
        db.flushAll();
        response << "+OK\r\n";
    }

    // Key/Value Operator
    else if(cmd == "SET") {
        if(tokens.size() < 3)
            response << "-Error: SET requires key and value\r\n";
        else {
            db.set(tokens[1], tokens[2]);
            response << "+OK\r\n";
        }
    }
    else if (cmd == "GET") {
        if(tokens.size() < 2) {
            response << "-Error: SET requires key\r\n";
        } else {
            std::string value;
            bool isValid = db.get(tokens[1], value);
            if(isValid)
                response << "$" << value.size() << "\r\n" << value << "\r\n";
            else
                response << "$-1\r\n";
        }
    }
    else if(cmd == "KEYS") {
        auto allKeys = db.keys();
        response << "*" << allKeys.size() << "\r\n";
        for(const auto& key : allKeys)
            response << "$" << key.size() << "\r\n" << key << "\r\n";
    }
    else if(cmd == "TYPE") {
        if(tokens.size() < 2)
            response << "-Error: TYPE requires key\r\n";
        else
            response << "+" << db.type(tokens[1]) << "\r\n";
    }
    else if(cmd == "DEL" || cmd == "UNLINK") {
        if(tokens.size() < 2)
            response << "-Error: " << cmd << " requires key\r\n";
        else {
            bool isDeleted = db.del(tokens[1]);
            response << ":" << (isDeleted ? 1 : 0) << "\r\n";
        }
    }
    else if(cmd == "EXPIRE") {
        if(tokens.size() < 3)
            response << "-Error: " << cmd << " requires key and time in seconds\r\n";
        else {
            bool isExpired = db.expire(tokens[1], tokens[2]);
            if(isExpired)
                response << "+Ok\r\n";
        }
    }
    else if(cmd == "RENAME") {
        if(tokens.size() < 3)
            response << "-Error: " << cmd << " requires old key and new key\r\n";
        else {
            bool isRenamed = db.rename(tokens[1], tokens[2]);
            if(isRenamed)
                response << "+Ok\r\n";
        }
    }
    else {
        response << "-Error: Unknow command\r\n";
    }

    return response.str();
}
