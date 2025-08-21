#include "../include/Response.hpp"
#include "../include/Utils.hpp"
#include <fstream>
#include <sstream>
#include <dirent.h>

Response::Response() : status_code(HTTP_OK), is_sent(false) {
    setStatusMessage();
}

Response::~Response() {}

void Response::setStatus(int code) {
    status_code = code;
    setStatusMessage();
}

void Response::setHeader(const std::string& name, const std::string& value) {
    headers[name] = value;
}

void Response::setBody(const std::string& content) {
    body = content;
    setHeader("Content-Length", Utils::toString(body.length()));
}

void Response::setBodyFromFile(const std::string& filename) {
    std::ifstream file(filename.c_str(), std::ios::binary);
    if (!file.is_open()) {
        setStatus(HTTP_NOT_FOUND);
        Utils::logError("Failed to open file for response body: " + filename + " (errno: " + Utils::getErrorMessage(errno) + ")");
        return;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    body = buffer.str();
    
    setHeader("Content-Length", Utils::toString(body.length()));
    setHeader("Content-Type", getContentType(filename));

    Utils::logInfo("Set body from file: " + filename + ", Body length: " + Utils::toString(body.length()) + " bytes.");
}

void Response::setStatusMessage() {
    status_message = Utils::getStatusMessage(status_code);
}

std::string Response::getContentType(const std::string& filename) {
    return Utils::getMimeType(filename);
}

std::string Response::generateErrorPage(int code) {
    std::ostringstream html;
    html << "<!DOCTYPE html>\n";
    html << "<html>\n";
    html << "<head>\n";
    html << "    <title>" << code << " " << Utils::getStatusMessage(code) << "</title>\n";
    html << "    <style>\n";
    html << "        body { font-family: Arial, sans-serif; text-align: center; margin-top: 50px; }\n";
    html << "        h1 { color: #333; }\n";
    html << "        p { color: #666; }\n";
    html << "    </style>\n";
    html << "</head>\n";
    html << "<body>\n";
    html << "    <h1>" << code << " " << Utils::getStatusMessage(code) << "</h1>\n";
    html << "    <p>The requested resource could not be found or processed.</p>\n";
    html << "</body>\n";
    html << "</html>\n";
    return html.str();
}

std::string Response::generateDirectoryListing(const std::string& path, const std::string& uri) {
    std::ostringstream html;
    html << "<!DOCTYPE html>\n";
    html << "<html>\n";
    html << "<head>\n";
    html << "    <title>Index of " << uri << "</title>\n";
    html << "    <style>\n";
    html << "        body { font-family: Arial, sans-serif; margin: 20px; }\n";
    html << "        h1 { color: #333; }\n";
    html << "        table { width: 100%; border-collapse: collapse; margin-top: 20px; }\n";
    html << "        th, td { padding: 8px; text-align: left; border-bottom: 1px solid #ddd; }\n";
    html << "        th { background-color: #f2f2f2; }\n";
    html << "        a { text-decoration: none; color: #0066cc; }\n";
    html << "        a:hover { text-decoration: underline; }\n";
    html << "    </style>\n";
    html << "</head>\n";
    html << "<body>\n";
    html << "    <h1>Index of " << uri << "</h1>\n";
    html << "    <table>\n";
    html << "        <tr><th>Name</th><th>Size</th><th>Last Modified</th></tr>\n";
    
    DIR* dir = opendir(path.c_str());
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != NULL) {
            std::string name = entry->d_name;
            if (name == "." || name == "..") continue;
            
            std::string full_path = path + "/" + name;
            struct stat st;
            if (stat(full_path.c_str(), &st) == 0) {
                std::string link = uri;
                if (link[link.length() - 1] != '/') link += "/";
                link += name;
                
                html << "        <tr>\n";
                html << "            <td><a href=\"" << link << "\">" << name;
                if (S_ISDIR(st.st_mode)) html << "/";
                html << "</a></td>\n";
                
                if (S_ISDIR(st.st_mode)) {
                    html << "            <td>-</td>\n";
                } else {
                    html << "            <td>" << st.st_size << " bytes</td>\n";
                }
                
                char time_str[100];
                strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&st.st_mtime));
                html << "            <td>" << time_str << "</td>\n";
                html << "        </tr>\n";
            }
        }
        closedir(dir);
    }
    
    html << "    </table>\n";
    html << "</body>\n";
    html << "</html>\n";
    return html.str();
}

void Response::sendFile(const std::string& filename) {
    if (!Utils::fileExists(filename)) {
        sendError(HTTP_NOT_FOUND);
        return;
    }
    
    if (!Utils::isReadable(filename)) {
        sendError(HTTP_FORBIDDEN);
        return;
    }
    
    setStatus(HTTP_OK);
    setBodyFromFile(filename);
}

void Response::sendError(int code, const std::string& custom_message) {
    setStatus(code);
    setHeader("Content-Type", CONTENT_TYPE_HTML);
    
    if (!custom_message.empty()) {
        setBody(custom_message);
    } else {
        setBody(generateErrorPage(code));
    }
}

void Response::sendError(int code, const ServerConfig& config, const std::string& root_path) {
    setStatus(code);
    setHeader("Content-Type", CONTENT_TYPE_HTML);
    
    // Try to use custom error page first
    if (!tryCustomErrorPage(code, config.error_pages, root_path)) {
        // Fall back to default error page
        setBody(generateErrorPage(code));
    }
}

bool Response::tryCustomErrorPage(int code, const std::map<int, std::string>& error_pages, const std::string& root_path) {
    std::map<int, std::string>::const_iterator it = error_pages.find(code);
    if (it != error_pages.end()) {
        std::string error_page_path = root_path + it->second;
        if (Utils::fileExists(error_page_path)) {
            setBodyFromFile(error_page_path);
            return true;
        } else {
            Utils::logError("Custom error page not found: " + error_page_path);
        }
    }
    return false;
}

void Response::sendRedirect(const std::string& location) {
    setStatus(HTTP_FOUND);
    setHeader("Location", location);
    setHeader("Content-Type", CONTENT_TYPE_HTML);
    setBody("<html><body><h1>302 Found</h1><p>The document has moved <a href=\"" + location + "\">here</a>.</p></body></html>");
}

void Response::sendDirectoryListing(const std::string& path, const std::string& uri) {
    setStatus(HTTP_OK);
    setHeader("Content-Type", CONTENT_TYPE_HTML);
    setBody(generateDirectoryListing(path, uri));
}

// Getters
int Response::getStatusCode() const {
    return status_code;
}

const std::map<std::string, std::string>& Response::getHeaders() const {
    return headers;
}

const std::string& Response::getBody() const {
    return body;
}

const std::string& Response::getStatusMessage() const {
    return status_message;
}

bool Response::isSent() const {
    return is_sent;
}

// Response building
std::string Response::buildResponse() {
    std::ostringstream response;
    
    // Status line
    response << "HTTP/1.1 " << status_code << " " << status_message << "\r\n";
    
    // Headers
    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); 
         it != headers.end(); ++it) {
        response << it->first << ": " << it->second << "\r\n";
    }
    
    // Add Connection header if not present
    response << "Connection: close\r\n";
    
    // Empty line to separate headers from body
    response << "\r\n";
    
    // Body
    response << body;
    
    return response.str();
}

void Response::markAsSent() {
    is_sent = true;
}

void Response::reset() {
    status_code = HTTP_OK;
    headers.clear();
    body.clear();
    setStatusMessage();
    is_sent = false;
}

void Response::print() const {
    std::cout << "Response:" << std::endl;
    std::cout << "  Status: " << status_code << " " << status_message << std::endl;
    std::cout << "  Headers:" << std::endl;
    
    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); 
         it != headers.end(); ++it) {
        std::cout << "    " << it->first << ": " << it->second << std::endl;
    }
    
    std::cout << "  Body Length: " << body.length() << std::endl;
    std::cout << "  Is Sent: " << (is_sent ? "Yes" : "No") << std::endl;
} 