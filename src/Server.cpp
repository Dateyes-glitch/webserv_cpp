#include "../include/Server.hpp"
#include "../include/Utils.hpp"
#include "../include/CGI.hpp"
#include <algorithm>
#include <cstring>
#include <fstream> // Required for std::ofstream

Server::Server() : running(false) {}

Server::Server(const Config& config) : running(false) {
    init(config);
}

Server::~Server() {
    cleanup();
}

void Server::init(const Config& config) {
    configs = config.getServers();
    setupServerSockets();
}

void Server::run() {
    running = true;
    Utils::logInfo("Server started and listening on " + Utils::toString(configs.size()) + " port(s)");
    
    while (running) {
        int poll_result = poll(&poll_fds[0], poll_fds.size(), 1000); // 1 second timeout
        
        if (poll_result > 0) {
            acceptNewConnections();
            handleClientEvents();
            removeDisconnectedClients();
        } else if (poll_result < 0 && errno != EINTR) {
            Utils::logError("Poll error: " + Utils::getErrorMessage(errno));
            break;
        }
        
        // Check for client timeouts
        for (std::vector<Client*>::iterator it = clients.begin(); it != clients.end(); ++it) {
            if ((*it)->isTimedOut(60)) { // 60 second timeout
                Utils::logInfo("Client timeout: " + (*it)->getClientInfo());
                (*it)->disconnect();
            }
        }
    }
}

void Server::stop() {
    running = false;
    Utils::logInfo("Server stopping...");
}

void Server::setupServerSockets() {
    for (std::vector<ServerConfig>::const_iterator it = configs.begin(); it != configs.end(); ++it) {
        int server_socket = socket(AF_INET, SOCK_STREAM, 0);
        if (server_socket == -1) {
            Utils::logError("Failed to create socket: " + Utils::getErrorMessage(errno));
            continue;
        }
        
        // Set socket options
        Utils::setReuseAddr(server_socket);
        Utils::setNonBlocking(server_socket);
        
        // Bind socket
        struct sockaddr_in server_addr;
        std::memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(it->port);
        server_addr.sin_addr.s_addr = inet_addr(it->host.c_str());
        
        if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
            Utils::logError("Failed to bind socket to " + it->host + ":" + Utils::toString(it->port) + 
                           ": " + Utils::getErrorMessage(errno));
            close(server_socket);
            continue;
        }
        
        // Listen for connections
        if (listen(server_socket, SOMAXCONN) == -1) {
            Utils::logError("Failed to listen on socket: " + Utils::getErrorMessage(errno));
            close(server_socket);
            continue;
        }
        
        server_sockets.push_back(server_socket);
        
        // Add to poll array
        struct pollfd pfd;
        pfd.fd = server_socket;
        pfd.events = POLLIN;
        pfd.revents = 0;
        poll_fds.push_back(pfd);
        
        Utils::logInfo("Server listening on " + it->host + ":" + Utils::toString(it->port));
    }
}

void Server::acceptNewConnections() {
    for (size_t i = 0; i < server_sockets.size(); ++i) {
        if (poll_fds[i].revents & POLLIN) {
            struct sockaddr_in client_addr;
            socklen_t client_addr_size = sizeof(client_addr);
            
            int client_socket = accept(server_sockets[i], (struct sockaddr*)&client_addr, &client_addr_size);
            if (client_socket != -1) {
                std::string client_ip = inet_ntoa(client_addr.sin_addr);
                int client_port = ntohs(client_addr.sin_port);
                
                addClient(client_socket, client_ip, client_port);
                Utils::logInfo("New connection from " + client_ip + ":" + Utils::toString(client_port));
            }
        }
    }
}

void Server::handleClientEvents() {
    // Iterate through client sockets in poll_fds (starting after server sockets)
    for (size_t i = server_sockets.size(); i < poll_fds.size(); ++i) {
        // Find corresponding client
        Client* client = NULL;
        for (std::vector<Client*>::iterator it = clients.begin(); it != clients.end(); ++it) {
            if ((*it)->getSocketFd() == poll_fds[i].fd) {
                client = *it;
                break;
            }
        }
        
        if (!client) continue; // Should not happen, but a safety check

        if (poll_fds[i].revents & POLLIN) {
            if (!client->readData()) {
                // Client disconnected or error occurred (already handled by readData disconnect)
                continue;
            }
            
            if (client->isRequestComplete()) {
                handleRequest(client); // This populates client->response
                // After handling the request and preparing the response, enable POLLOUT
                // We need to find the correct pollfd entry to modify its events
                // The 'i' index corresponds to this client's pollfd entry.
                poll_fds[i].events |= POLLOUT; // ENABLE POLLOUT for this client
                Utils::logInfo("Enabled POLLOUT for client " + client->getClientInfo() + " (FD: " + Utils::toString(client->getSocketFd()) + ") after request complete.");
            }
        }
        
        // Handle POLLOUT only if client is connected AND the response is not yet sent
        if (poll_fds[i].revents & POLLOUT) {
            // Check if there is data to send and it hasn't been sent yet
            if (client->hasDataToSend()) { // hasDataToSend checks if !response.isSent()
                 client->writeData(); // This will try to send the response
                 if (client->getResponse().isSent()) { // If the response was fully sent
                    poll_fds[i].events &= ~POLLOUT; // DISABLE POLLOUT after response sent
                    Utils::logInfo("Disabled POLLOUT for client " + client->getClientInfo() + " (FD: " + Utils::toString(client->getSocketFd()) + ") after response fully sent.");
                 }
            } else {
                 // If POLLOUT fires but there's nothing to send or it was already sent,
                 // it means the event wasn't cleared. Clear it now.
                 poll_fds[i].events &= ~POLLOUT;
                 Utils::logInfo("POLLOUT fired for client " + client->getClientInfo() + " but no data to send. Disabling POLLOUT.");
            }
        }
    }
}

void Server::removeDisconnectedClients() {
    std::vector<Client*>::iterator it = clients.begin();
    while (it != clients.end()) {
        if (!(*it)->isConnected()) {
            // Remove from poll array
            for (std::vector<struct pollfd>::iterator poll_it = poll_fds.begin(); 
                 poll_it != poll_fds.end(); ++poll_it) {
                if (poll_it->fd == (*it)->getSocketFd()) {
                    poll_fds.erase(poll_it);
                    break;
                }
            }
            
            delete *it;
            it = clients.erase(it);
        } else {
            ++it;
        }
    }
}

void Server::handleRequest(Client* client) {
    const Request& request = client->getRequest();
    Response& response = client->getResponse();
    
    // Find matching server configuration
    ServerConfig* config = NULL;
    for (std::vector<ServerConfig>::iterator it = configs.begin(); it != configs.end(); ++it) {
        if (it->port == 8080) { // For now, use default port
            config = &(*it);
            break;
        }
    }
    
    if (!config) {
        response.sendError(HTTP_INTERNAL_SERVER_ERROR);
        return;
    }
    
    // Find matching location
    Location location = findLocation(request.getUri(), *config);
    
    // Check if method is allowed
    if (!isMethodAllowed(request.getMethod(), location)) {
        response.sendError(HTTP_METHOD_NOT_ALLOWED, *config);
        return;
    }
    
    // Handle redirect
    if (!location.redirect.empty()) {
        response.sendRedirect(location.redirect);
        return;
    }
    
    // Build file path
    std::string file_path = buildFilePath(request.getUri(), location);
    
    // Handle different HTTP methods
    if (request.getMethod() == METHOD_GET) {
        handleGetRequest(request, response, file_path, location, *config);
    } else if (request.getMethod() == METHOD_POST) {
        handlePostRequest(request, response, file_path, location, *config);
    } else if (request.getMethod() == METHOD_DELETE) {
        handleDeleteRequest(request, response, file_path, location, *config);
    } else {
        response.sendError(HTTP_METHOD_NOT_ALLOWED, *config);
    }
}

void Server::handleGetRequest(const Request& request, Response& response, 
                             const std::string& file_path, const Location& location, 
                             const ServerConfig& config) {
    if (Utils::isDirectory(file_path)) {
        if (location.directory_listing) {
            response.sendDirectoryListing(file_path, request.getUri());
        } else {
            // Try to serve index file
            std::string index_path = file_path + "/" + location.index;
            if (Utils::fileExists(index_path)) {
                response.sendFile(index_path);
            } else {
                response.sendError(HTTP_FORBIDDEN, config);
            }
        }
    } else if (Utils::fileExists(file_path)) {
        // Check if it's a CGI script
        if (CGI::isCGIScript(file_path, location.cgi_extensions)) {
            handleCGIRequest(request, response, file_path, location, config);
        } else {
            response.sendFile(file_path);
        }
    } else {
        response.sendError(HTTP_NOT_FOUND, config);
    }
}

void Server::handlePostRequest(const Request& request, Response& response, 
                              const std::string& file_path, const Location& location, 
                              const ServerConfig& config) {
    // Check content length
    if (request.getContentLength() > config.max_body_size) {
        Utils::logError("Request entity too large for client " + request.getUri()); // Added log
        response.sendError(HTTP_REQUEST_ENTITY_TOO_LARGE, config);
        return;
    }
    
    // Handle file upload
    if (!location.upload_path.empty()) {
        // ACTUAL FILE UPLOAD LOGIC STARTS HERE
        // For uploads, we need to use upload_path instead of the file_path from buildFilePath
        std::string upload_file_path = location.upload_path + "/" + Utils::getFileName(file_path);
        Utils::logInfo("Upload path: " + upload_file_path + " (original file_path: " + file_path + ")");
        
        std::ofstream outfile(upload_file_path.c_str(), std::ios::binary);
        if (!outfile.is_open()) {
            Utils::logError("Failed to open file for writing during upload: " + upload_file_path + " (errno: " + Utils::getErrorMessage(errno) + ")"); // Added log
            response.sendError(HTTP_INTERNAL_SERVER_ERROR, "Failed to save file on server.");
            return;
        }
        
        outfile << request.getBody(); // Write the request body to the file
        outfile.close();
        
        if (outfile.fail()) { // Check for write errors
            Utils::logError("Error writing file during upload: " + upload_file_path + " (errno: " + Utils::getErrorMessage(errno) + ")"); // Added log
            response.sendError(HTTP_INTERNAL_SERVER_ERROR, "Error writing file to disk.");
            return;
        }

        Utils::logInfo("File uploaded successfully to: " + upload_file_path + " with size " + Utils::toString(request.getBody().length()) + " bytes."); // Added log
        response.setStatus(HTTP_CREATED);
        response.setHeader("Content-Type", CONTENT_TYPE_PLAIN);
        response.setBody("File uploaded successfully to " + Utils::getFileName(file_path)); // Indicate filename
        // END ACTUAL FILE UPLOAD LOGIC
    } else if (CGI::isCGIScript(file_path, location.cgi_extensions)) {
        handleCGIRequest(request, response, file_path, location, config);
    } else {
        response.sendError(HTTP_METHOD_NOT_ALLOWED, config);
    }
}

void Server::handleDeleteRequest(const Request& request, Response& response, 
                                const std::string& file_path, const Location& location,
                                const ServerConfig& config) {
    (void)request;
    
    // For upload location, map the URI to the uploads directory
    std::string delete_path = file_path;
    Utils::logInfo("DELETE - Location path: '" + location.path + "', URI: '" + request.getUri() + "'");
    
    if ((location.path == "/upload" || location.path == "/uploads") && !location.upload_path.empty()) {
        // Extract the filename from the URI
        std::string uri = request.getUri();
        std::string filename = uri.substr(location.path.length());
        
        // Remove leading slash if present
        if (!filename.empty() && filename[0] == '/') {
            filename = filename.substr(1);
        }
        
        // Build path in uploads directory
        if (!filename.empty()) {
            delete_path = location.upload_path + "/" + filename;
            Utils::logInfo("DELETE request: " + uri + " -> " + delete_path);
        } else {
            response.sendError(HTTP_BAD_REQUEST, config);
            return;
        }
    }
    
    if (Utils::fileExists(delete_path)) {
        if (unlink(delete_path.c_str()) == 0) {
            response.setStatus(HTTP_NO_CONTENT);
        } else {
            response.sendError(HTTP_FORBIDDEN, config);
        }
    } else {
        response.sendError(HTTP_NOT_FOUND, config);
    }
}

void Server::handleCGIRequest(const Request& request, Response& response, 
                             const std::string& file_path, const Location& location, 
                             const ServerConfig& config) {
    // Find the interpreter for this file type
    std::string file_extension = Utils::getScriptExtension(file_path);
    std::map<std::string, std::string>::const_iterator it = location.cgi_extensions.find(file_extension);
    std::string interpreter = (it != location.cgi_extensions.end()) ? it->second : "";
    
    CGI cgi;
    cgi.setScriptPath(file_path);
    cgi.setRequest(request);
    cgi.setDocumentRoot(location.root);
    cgi.setServerInfo(config.server_name, Utils::toString(config.port));
    cgi.setInterpreter(interpreter);
    
    std::string cgi_output = cgi.execute();
    if (!cgi_output.empty()) {
        response.setStatus(HTTP_OK);
        response.setHeader("Content-Type", CONTENT_TYPE_HTML);
        response.setBody(cgi_output);
    } else {
        response.sendError(HTTP_INTERNAL_SERVER_ERROR, config);
    }
}

Location Server::findLocation(const std::string& uri, const ServerConfig& config) {
    // Find the most specific matching location
    Location best_match;
    size_t best_length = 0;
    
    for (std::vector<Location>::const_iterator it = config.locations.begin(); 
         it != config.locations.end(); ++it) {
        if (uri.find(it->path) == 0 && it->path.length() > best_length) {
            best_match = *it;
            best_length = it->path.length();
        }
    }
    
    return best_match;
}

std::string Server::buildFilePath(const std::string& uri, const Location& location) {
    std::string relative_path = uri.substr(location.path.length());
    if (relative_path.empty() || relative_path[0] != '/') {
        relative_path = "/" + relative_path;
    }
    
    return location.root + relative_path;
}

bool Server::isMethodAllowed(const std::string& method, const Location& location) {
    if (location.allowed_methods.empty()) {
        return true; // Allow all methods if none specified
    }
    
    return std::find(location.allowed_methods.begin(), location.allowed_methods.end(), method) 
           != location.allowed_methods.end();
}

void Server::handleError(Client* client, int error_code) {
    client->getResponse().sendError(error_code);
}

// Public methods
void Server::addServerConfig(const ServerConfig& config) {
    configs.push_back(config);
}

const std::vector<ServerConfig>& Server::getConfigs() const {
    return configs;
}

void Server::addClient(int fd, const std::string& ip, int port) {
    Client* client = new Client(fd, ip, port);
    clients.push_back(client);
    
    // Add to poll array
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLIN; // CHANGE THIS LINE: ONLY POLLIN initially
    pfd.revents = 0;
    poll_fds.push_back(pfd);
    
    Utils::logInfo("New client added (FD: " + Utils::toString(fd) + ") from " + ip + ":" + Utils::toString(port)); // Added for clarity
}

void Server::removeClient(Client* client) {
    std::vector<Client*>::iterator it = std::find(clients.begin(), clients.end(), client);
    if (it != clients.end()) {
        // Remove from poll array
        for (std::vector<struct pollfd>::iterator poll_it = poll_fds.begin(); 
             poll_it != poll_fds.end(); ++poll_it) {
            if (poll_it->fd == client->getSocketFd()) {
                poll_fds.erase(poll_it);
                break;
            }
        }
        
        delete *it;
        clients.erase(it);
    }
}

bool Server::isRunning() const {
    return running;
}

int Server::getClientCount() const {
    return clients.size();
}

void Server::cleanup() {
    // Close server sockets
    for (std::vector<int>::iterator it = server_sockets.begin(); it != server_sockets.end(); ++it) {
        close(*it);
    }
    
    // Close client connections
    for (std::vector<Client*>::iterator it = clients.begin(); it != clients.end(); ++it) {
        delete *it;
    }
    
    server_sockets.clear();
    clients.clear();
    poll_fds.clear();
} 