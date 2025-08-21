#include "../include/Config.hpp"
#include "../include/Utils.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

Config::Config() : config_file("") {}

Config::Config(const std::string& filename) : config_file(filename) {
    loadConfig(filename);
}

Config::~Config() {}

void Config::loadConfig(const std::string& filename) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open configuration file: " + filename);
    }
    
    std::string line;
    
    while (std::getline(file, line)) {
        line = trim(line);
        
        // Skip empty lines and comments
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        // Parse server block
        if (line == "server {") 
        {
            ServerConfig server;
            parseServerBlock(file, server);
            servers.push_back(server);
        }
    }
    
    file.close();
    
    if (servers.empty()) {
        throw std::runtime_error("No server blocks found in configuration file");
    }
}

void Config::loadDefaultConfig() {
    servers.clear();
    
    ServerConfig server;
    server.host = DEFAULT_HOST;
    server.port = DEFAULT_PORT;
    server.server_name = "webserv";
    server.max_body_size = 1024 * 1024; // 1MB
    
    // Default error pages
    server.error_pages[HTTP_NOT_FOUND] = "/404.html";
    server.error_pages[HTTP_FORBIDDEN] = "/403.html";
    server.error_pages[HTTP_INTERNAL_SERVER_ERROR] = "/500.html";
    
    // Default location
    Location location;
    location.path = "/";
    location.root = "./www";
    location.index = "index.html";
    location.directory_listing = false;
    location.allowed_methods.push_back(METHOD_GET);
    location.allowed_methods.push_back(METHOD_POST);
    
    // CGI extensions
    location.cgi_extensions["php"] = "/usr/bin/php-cgi";
    location.cgi_extensions["py"] = "/usr/bin/python3";
    
    server.locations.push_back(location);
    servers.push_back(server);
}

void Config::parseServerBlock(std::ifstream& file, ServerConfig& server) {
    std::string line;
    int brace_count = 1;
    
    while (std::getline(file, line)) {
        line = trim(line);
        
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        if (line == "{") {
            brace_count++;
        } else if (line == "}") {
            brace_count--;
            if (brace_count == 0) break;
        } else if (line.find("location") == 0) {
            // Parse location block
            Location location;
            size_t location_start = line.find("location") + 8; // Skip "location"
            std::string location_part = line.substr(location_start);
            location_part = trim(location_part);
            
            // Extract the path (everything before the opening brace)
            size_t brace_pos = location_part.find("{");
            if (brace_pos != std::string::npos) {
                location.path = trim(location_part.substr(0, brace_pos));
            } else {
                // If no brace on this line, read next line
                std::getline(file, line);
                line = trim(line);
                if (line.find("{") != std::string::npos) {
                    size_t space_pos = line.find(" ");
                    if (space_pos != std::string::npos) {
                        location.path = line.substr(0, space_pos);
                    }
                }
            }
            
            parseLocationBlock(file, location);
            server.locations.push_back(location);
        } else {
            // Parse server directives
            std::vector<std::string> tokens = split(line, ' ');
            if (tokens.size() < 2) continue;
            
            std::string directive = tokens[0];
            std::string value = tokens[1];
            
            // Remove semicolon from value if present
            if (!value.empty() && value[value.length() - 1] == ';') {
                value = value.substr(0, value.length() - 1);
            }
            
            if (directive == "listen") {
                size_t colon_pos = value.find(':');
                if (colon_pos != std::string::npos) {
                    server.host = value.substr(0, colon_pos);
                    server.port = std::atoi(value.substr(colon_pos + 1).c_str());
                } else {
                    server.port = std::atoi(value.c_str());
                }
            } else if (directive == "server_name") {
                server.server_name = value;
            } else if (directive == "client_max_body_size") {
                server.max_body_size = std::atoi(value.c_str());
            } else if (directive == "error_page") {
                if (tokens.size() >= 3) {
                    int error_code = std::atoi(tokens[1].c_str());
                    std::string error_page = tokens[2];
                    // Remove semicolon from error_page if present
                    if (!error_page.empty() && error_page[error_page.length() - 1] == ';') {
                        error_page = error_page.substr(0, error_page.length() - 1);
                    }
                    server.error_pages[error_code] = error_page;
                }
            }
        }
    }
}

void Config::parseLocationBlock(std::ifstream& file, Location& location) {
    std::string line;
    int brace_count = 1;
    
    while (std::getline(file, line)) {
        line = trim(line);
        
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        if (line == "{") {
            brace_count++;
        } else if (line == "}") {
            brace_count--;
            if (brace_count == 0) break;
        } else {
            std::vector<std::string> tokens = split(line, ' ');
            if (tokens.size() < 2) continue;
            
            std::string directive = tokens[0];
            std::string value = tokens[1];
            
            // Remove semicolon from value if present
            if (!value.empty() && value[value.length() - 1] == ';') {
                value = value.substr(0, value.length() - 1);
            }
            
            if (directive == "root") {
                location.root = value;
            } else if (directive == "index") {
                location.index = value;
            } else if (directive == "upload_path") {
                location.upload_path = value;
            } else if (directive == "autoindex") {
                location.directory_listing = (value == "on");
            } else if (directive == "allowed_methods") {
                location.allowed_methods.clear();
                for (size_t i = 1; i < tokens.size(); ++i) {
                    std::string method = tokens[i];
                    // Remove semicolon from method if present
                    if (!method.empty() && method[method.length() - 1] == ';') {
                        method = method.substr(0, method.length() - 1);
                    }
                    location.allowed_methods.push_back(method);
                }
            } else if (directive == "return") {
                location.redirect = value;
            } else if (directive == "cgi") {
                if (tokens.size() >= 3) {
                    std::string extension = tokens[1];
                    // Remove leading dot from extension if present to match Utils::getFileExtension
                    if (!extension.empty() && extension[0] == '.') {
                        extension = extension.substr(1);
                    }
                    
                    // Reconstruct the full interpreter path (handle spaces in path)
                    std::string interpreter;
                    for (size_t i = 2; i < tokens.size(); ++i) {
                        if (i > 2) interpreter += " ";
                        interpreter += tokens[i];
                    }
                    
                    // Remove semicolon from interpreter if present
                    if (!interpreter.empty() && interpreter[interpreter.length() - 1] == ';') {
                        interpreter = interpreter.substr(0, interpreter.length() - 1);
                    }
                    
                    location.cgi_extensions[extension] = interpreter;
                }
            }
        }
    }
}

std::string Config::trim(const std::string& str) {
    return Utils::trim(str);
}

std::vector<std::string> Config::split(const std::string& str, char delimiter) {
    return Utils::split(str, delimiter);
}

bool Config::isValidPort(int port) {
    return port > 0 && port <= 65535;
}

bool Config::isValidHost(const std::string& host) {
    return !host.empty();
}

const std::vector<ServerConfig>& Config::getServers() const {
    return servers;
}

void Config::printConfig() const {
    std::cout << "Configuration loaded with " << servers.size() << " server(s):" << std::endl;
    
    for (size_t i = 0; i < servers.size(); ++i) {
        const ServerConfig& server = servers[i];
        std::cout << "Server " << (i + 1) << ":" << std::endl;
        std::cout << "  Host: " << server.host << std::endl;
        std::cout << "  Port: " << server.port << std::endl;
        std::cout << "  Server Name: " << server.server_name << std::endl;
        std::cout << "  Max Body Size: " << server.max_body_size << std::endl;
        std::cout << "  Locations: " << server.locations.size() << std::endl;
        
        for (size_t j = 0; j < server.locations.size(); ++j) {
            const Location& location = server.locations[j];
            std::cout << "    Location " << (j + 1) << ": " << location.path << std::endl;
            std::cout << "      Root: " << location.root << std::endl;
            std::cout << "      Index: " << location.index << std::endl;
            std::cout << "      Directory Listing: " << (location.directory_listing ? "on" : "off") << std::endl;
        }
        std::cout << std::endl;
    }
} 