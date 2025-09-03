#include "Server.h"
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
#include <fcntl.h>
#include <iostream>
#include <fstream>

Server::Server(int port, const std::string& webRoot, size_t threadPoolSize)
    : port(port), webRoot(webRoot), pool(threadPoolSize) {}

Server::~Server() {
    if(serverFd >= 0) close(serverFd);
}

void Server::createSocket() {
    serverFd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if(serverFd < 0) throw std::runtime_error("Socket creation failed");

    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if(bind(serverFd, (sockaddr*)&address, sizeof(address)) < 0)
        throw std::runtime_error("Bind failed");

    if(listen(serverFd, SOMAXCONN) < 0)
        throw std::runtime_error("Listen failed");
}

void Server::run() {
    createSocket();
    std::cout << "Server running on port " << port << std::endl;
    startEpollLoop();
}

void Server::startEpollLoop() const {
    int epollFd = epoll_create1(0);
    if(epollFd < 0) throw std::runtime_error("epoll_create1 failed");

    epoll_event event{};
    event.events = EPOLLIN;
    event.data.fd = serverFd;
    epoll_ctl(epollFd, EPOLL_CTL_ADD, serverFd, &event);

    const int MAX_EVENTS = 64;
    epoll_event events[MAX_EVENTS];

    while(true) {
        int n = epoll_wait(epollFd, events, MAX_EVENTS, -1);
        for(int i = 0; i < n; i++) {
            if(events[i].data.fd == serverFd) {
                // Accept new connection
                sockaddr_in clientAddr{};
                socklen_t clientLen = sizeof(clientAddr);
                int clientFd = accept4(serverFd, (sockaddr*)&clientAddr, &clientLen, SOCK_NONBLOCK);
                if(clientFd < 0) continue;

                event.events = EPOLLIN | EPOLLET;
                event.data.fd = clientFd;
                epoll_ctl(epollFd, EPOLL_CTL_ADD, clientFd, &event);
            } else {
                // Handle client data
                pool.enqueue([this, fd = events[i].data.fd] { this->handleClient(fd); });
            }
        }
    }
}

void Server::handleClient(int clientFd) const {
    char buffer[4096];
    ssize_t bytesRead = read(clientFd, buffer, sizeof(buffer));
    if(bytesRead > 0) {
        // Simple HTTP response (for demonstration)
        std::string response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n\r\nHello from Atlas Server!";
        send(clientFd, response.c_str(), response.size(), 0);
    }
    close(clientFd);
}