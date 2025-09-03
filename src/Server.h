#ifndef SERVER_H
#define SERVER_H

#include <string>
#include <thread>
#include "ThreadPool.h"

class Server {
public:
    Server(int port, const std::string& webRoot, size_t threadPoolSize = 4);
    ~Server();
    void run(); // Starts the server

private:
    int port;
    std::string webRoot;
    int serverFd; // Server socket file descriptor
    ThreadPool pool;

    void createSocket();
    void startEpollLoop() const;
    void handleClient(int clientFd) const;
    std::string readFile(const std::string& path) const;
};

#endif