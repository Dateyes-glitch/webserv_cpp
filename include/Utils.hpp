#ifndef UTILS_HPP
#define UTILS_HPP

#include "webserv.hpp"

namespace Utils {
    // String utilities
    std::string toString(size_t value);
    std::string toString(int value);
    std::string trim(const std::string& str);
    std::vector<std::string> split(const std::string& str, char delimiter);
    std::string toLower(const std::string& str);
    std::string toUpper(const std::string& str);
    bool startsWith(const std::string& str, const std::string& prefix);
    bool endsWith(const std::string& str, const std::string& suffix);
    std::string urlDecode(const std::string& str);
    std::string urlEncode(const std::string& str);
    
    // File utilities
    bool fileExists(const std::string& path);
    bool isDirectory(const std::string& path);
    bool isReadable(const std::string& path);
    bool isWritable(const std::string& path);
    bool isExecutable(const std::string& path);
    std::string getFileExtension(const std::string& filename);
    std::string getFileName(const std::string& path);
    std::string getDirectory(const std::string& path);
    size_t getFileSize(const std::string& path);
    
    // Network utilities
    std::string getClientIP(int socket_fd);
    int getClientPort(int socket_fd);
    void setNonBlocking(int fd);
    void setReuseAddr(int fd);
    
    // Time utilities
    std::string getCurrentTime();
    std::string formatTime(time_t timestamp);
    
    // HTTP utilities
    std::string getMimeType(const std::string& filename);
    std::string getStatusMessage(int status_code);
    bool isValidHttpVersion(const std::string& version);
    
    // CGI utilities
    std::string getScriptExtension(const std::string& filename);
    bool isCGIScript(const std::string& filename, const std::map<std::string, std::string>& cgi_extensions);
    
    // Error handling
    std::string getErrorMessage(int errno_value);
    void logError(const std::string& message);
    void logInfo(const std::string& message);
}

#endif 