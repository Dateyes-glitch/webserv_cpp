#ifndef CLIENT_HPP
#define CLIENT_HPP

#include "webserv.hpp"
#include "Request.hpp"
#include "Response.hpp"

class Client {
private:
    int socket_fd;
    std::string buffer;
    Request request;
    Response response;
    bool is_connected;
    time_t last_activity;
    std::string client_ip;
    int client_port;
    size_t send_offset; // Track how much data has been sent for partial sends
    
    void parseRequest();
    void handleRequest();
    void sendResponse();

public:
    Client(int fd, const std::string& ip, int port);
    ~Client();
    
    // Connection management
    int getSocketFd() const;
    bool isConnected() const;
    void disconnect();
    time_t getLastActivity() const;
    void updateActivity();
    
    // I/O operations
    bool readData();
    bool writeData();
    bool hasDataToSend() const;
    
    // Request/Response handling
    void processRequest();
    bool isRequestComplete() const;
    void reset();
    
    // Access to request and response
    Request& getRequest();
    Response& getResponse();
    const Request& getRequest() const;
    const Response& getResponse() const;
    
    // Client info
    std::string getClientInfo() const;
    
    // Timeout management
    bool isTimedOut(time_t timeout_seconds) const;
};

#endif 