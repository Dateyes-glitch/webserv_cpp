#ifndef CONFIG_HPP
#define CONFIG_HPP

#include "webserv.hpp"
#include <fstream>
#include <sstream>

class Config {
private:
    std::vector<ServerConfig> servers;
    std::string config_file;
    
    void parseServerBlock(std::ifstream& file, ServerConfig& server);
    void parseLocationBlock(std::ifstream& file, Location& location);
    std::string trim(const std::string& str);
    std::vector<std::string> split(const std::string& str, char delimiter);
    bool isValidPort(int port);
    bool isValidHost(const std::string& host);

public:
    Config();
    Config(const std::string& filename);
    ~Config();
    
    void loadConfig(const std::string& filename);
    void loadDefaultConfig();
    const std::vector<ServerConfig>& getServers() const;
    void printConfig() const;
};

#endif 