#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include "webserv.hpp"
#include <fstream>

class Response {
private:
    int status_code;
    std::map<std::string, std::string> headers;
    std::string body;
    std::string status_message;
    bool is_sent;
    
    void setStatusMessage();
    std::string getContentType(const std::string& filename);
    std::string generateErrorPage(int code);
    std::string generateDirectoryListing(const std::string& path, const std::string& uri);
    bool tryCustomErrorPage(int code, const std::map<int, std::string>& error_pages, const std::string& root_path);

public:
    Response();
    ~Response();
    
    void setStatus(int code);
    void setHeader(const std::string& name, const std::string& value);
    void setBody(const std::string& content);
    void setBodyFromFile(const std::string& filename);
    
    // Response generation methods
    void sendFile(const std::string& filename);
    void sendError(int code, const std::string& custom_message = "");
    void sendError(int code, const ServerConfig& config, const std::string& root_path = "./www");
    void sendRedirect(const std::string& location);
    void sendDirectoryListing(const std::string& path, const std::string& uri);
    
    // Getters
    int getStatusCode() const;
    const std::map<std::string, std::string>& getHeaders() const;
    const std::string& getBody() const;
    const std::string& getStatusMessage() const;
    bool isSent() const;
    
    // Response building
    std::string buildResponse();
    void markAsSent();
    
    void reset();
    void print() const;
};

#endif 