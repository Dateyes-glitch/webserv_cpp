#include "../include/Utils.hpp"
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cctype>

namespace Utils {

// String utilities
std::string toString(size_t value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::string toString(int value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}
std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    
    while (std::getline(ss, token, delimiter)) {
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }
    return tokens;
}

std::string toLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::string toUpper(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}

bool startsWith(const std::string& str, const std::string& prefix) {
    if (str.length() < prefix.length()) return false;
    return str.compare(0, prefix.length(), prefix) == 0;
}

bool endsWith(const std::string& str, const std::string& suffix) {
    if (str.length() < suffix.length()) return false;
    return str.compare(str.length() - suffix.length(), suffix.length(), suffix) == 0;
}

std::string urlDecode(const std::string& str) {
    std::string result;
    for (size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '%' && i + 2 < str.length()) {
            int value;
            std::istringstream iss(str.substr(i + 1, 2));
            iss >> std::hex >> value;
            result += static_cast<char>(value);
            i += 2;
        } else if (str[i] == '+') {
            result += ' ';
        } else {
            result += str[i];
        }
    }
    return result;
}

std::string urlEncode(const std::string& str) {
    std::ostringstream escaped;
    escaped.fill('0');
    escaped << std::hex;
    
    for (std::string::const_iterator i = str.begin(); i != str.end(); ++i) {
        char c = (*i);
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            escaped << c;
        } else {
            escaped << '%' << std::setw(2) << int((unsigned char)c);
        }
    }
    return escaped.str();
}

// File utilities
bool fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

bool isDirectory(const std::string& path) {
    struct stat buffer;
    if (stat(path.c_str(), &buffer) != 0) return false;
    return S_ISDIR(buffer.st_mode);
}

bool isReadable(const std::string& path) {
    return access(path.c_str(), R_OK) == 0;
}

bool isWritable(const std::string& path) {
    return access(path.c_str(), W_OK) == 0;
}

bool isExecutable(const std::string& path) {
    return access(path.c_str(), X_OK) == 0;
}

std::string getFileExtension(const std::string& filename) {
    size_t pos = filename.find_last_of('.');
    if (pos == std::string::npos) return "";
    return filename.substr(pos + 1);
}

std::string getFileName(const std::string& path) {
    size_t pos = path.find_last_of('/');
    if (pos == std::string::npos) return path;
    return path.substr(pos + 1);
}

std::string getDirectory(const std::string& path) {
    size_t pos = path.find_last_of('/');
    if (pos == std::string::npos) return "";
    return path.substr(0, pos);
}

size_t getFileSize(const std::string& path) {
    struct stat buffer;
    if (stat(path.c_str(), &buffer) != 0) return 0;
    return buffer.st_size;
}

// Network utilities
std::string getClientIP(int socket_fd) {
    struct sockaddr_in addr;
    socklen_t addr_size = sizeof(struct sockaddr_in);
    getpeername(socket_fd, (struct sockaddr*)&addr, &addr_size);
    return inet_ntoa(addr.sin_addr);
}

int getClientPort(int socket_fd) {
    struct sockaddr_in addr;
    socklen_t addr_size = sizeof(struct sockaddr_in);
    getpeername(socket_fd, (struct sockaddr*)&addr, &addr_size);
    return ntohs(addr.sin_port);
}

void setNonBlocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

void setReuseAddr(int fd) {
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
}

// Time utilities
std::string getCurrentTime() {
    time_t now = time(0);
    return formatTime(now);
}

std::string formatTime(time_t timestamp) {
    struct tm* timeinfo = gmtime(&timestamp);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%a, %d %b %Y %H:%M:%S GMT", timeinfo);
    return std::string(buffer);
}

// HTTP utilities
std::string getMimeType(const std::string& filename) {
    std::string ext = toLower(getFileExtension(filename));
    
    if (ext == "html" || ext == "htm") return CONTENT_TYPE_HTML;
    if (ext == "css") return CONTENT_TYPE_CSS;
    if (ext == "js") return CONTENT_TYPE_JS;
    if (ext == "json") return CONTENT_TYPE_JSON;
    if (ext == "txt") return CONTENT_TYPE_PLAIN;
    if (ext == "jpg" || ext == "jpeg") return "image/jpeg";
    if (ext == "png") return "image/png";
    if (ext == "gif") return "image/gif";
    if (ext == "ico") return "image/x-icon";
    if (ext == "pdf") return "application/pdf";
    if (ext == "zip") return "application/zip";
    if (ext == "mp4") return "video/mp4";
    if (ext == "webm") return "video/webm";
    if (ext == "ogg") return "video/ogg";
    
    return CONTENT_TYPE_OCTET;
}

std::string getStatusMessage(int status_code) {
    switch (status_code) {
        case HTTP_OK: return "OK";
        case HTTP_CREATED: return "Created";
        case HTTP_NO_CONTENT: return "No Content";
        case HTTP_MOVED_PERMANENTLY: return "Moved Permanently";
        case HTTP_FOUND: return "Found";
        case HTTP_BAD_REQUEST: return "Bad Request";
        case HTTP_UNAUTHORIZED: return "Unauthorized";
        case HTTP_FORBIDDEN: return "Forbidden";
        case HTTP_NOT_FOUND: return "Not Found";
        case HTTP_METHOD_NOT_ALLOWED: return "Method Not Allowed";
        case HTTP_REQUEST_ENTITY_TOO_LARGE: return "Request Entity Too Large";
        case HTTP_INTERNAL_SERVER_ERROR: return "Internal Server Error";
        case HTTP_NOT_IMPLEMENTED: return "Not Implemented";
        case HTTP_BAD_GATEWAY: return "Bad Gateway";
        case HTTP_SERVICE_UNAVAILABLE: return "Service Unavailable";
        default: return "Unknown";
    }
}

bool isValidHttpVersion(const std::string& version) {
    return version == "HTTP/1.0" || version == "HTTP/1.1";
}

// CGI utilities
std::string getScriptExtension(const std::string& filename) {
    return getFileExtension(filename);
}

bool isCGIScript(const std::string& filename, const std::map<std::string, std::string>& cgi_extensions) {
    std::string ext = getScriptExtension(filename);
    return cgi_extensions.find(ext) != cgi_extensions.end();
}

// Error handling
std::string getErrorMessage(int errno_value) {
    return std::string(strerror(errno_value));
}

void logError(const std::string& message) {
    std::cerr << "[ERROR] " << getCurrentTime() << " - " << message << std::endl;
}

void logInfo(const std::string& message) {
    std::cout << "[INFO] " << getCurrentTime() << " - " << message << std::endl;
}

} // namespace Utils 