#ifndef SERVER_HPP
#define SERVER_HPP

#include "webserv.hpp"
#include "Config.hpp"
#include "Client.hpp"
#include <poll.h>

class Server {
private:
    std::vector<ServerConfig> configs;
    std::vector<int> server_sockets;
    std::vector<Client*> clients;
    std::vector<struct pollfd> poll_fds;
    bool running;
    
    void setupServerSockets();
    void acceptNewConnections();
    void handleClientEvents();
    void removeDisconnectedClients();
    void cleanup();
    
    // Request handling
    void handleRequest(Client* client);
    void handleGetRequest(const Request& request, Response& response, 
                         const std::string& file_path, const Location& location, 
                         const ServerConfig& config);
    void handlePostRequest(const Request& request, Response& response, 
                          const std::string& file_path, const Location& location, 
                          const ServerConfig& config);
    void handleDeleteRequest(const Request& request, Response& response, 
                            const std::string& file_path, const Location& location,
                            const ServerConfig& config);
    void handleCGIRequest(const Request& request, Response& response, 
                         const std::string& file_path, const Location& location, 
                         const ServerConfig& config);
    Location findLocation(const std::string& uri, const ServerConfig& config);
    std::string buildFilePath(const std::string& uri, const Location& location);
    bool isMethodAllowed(const std::string& method, const Location& location);
    
    // Error handling
    void handleError(Client* client, int error_code);

public:
    Server();
    Server(const Config& config);
    ~Server();
    
    void init(const Config& config);
    void run();
    void stop();
    
    // Configuration
    void addServerConfig(const ServerConfig& config);
    const std::vector<ServerConfig>& getConfigs() const;
    
    // Client management
    void addClient(int fd, const std::string& ip, int port);
    void removeClient(Client* client);
    
    // Server info
    bool isRunning() const;
    int getClientCount() const;
};

#endif 