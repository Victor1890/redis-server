#ifndef REDIS_SERVER_H
#define REDIS_SERVER_H

#include <atomic>
#include <string>

class Server {
public:
    Server(int _port);
    void run();
    void shutdown();

private:
    int port;
    int server_socket;
    std::atomic<bool> running;

    // Setup signal handling for graceful shutdown (ctrl + c)
    void setupSignalHandler(); 
};

#endif // REDIS_SERVER_H