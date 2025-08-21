#include "../include/webserv.hpp"
#include "../include/Config.hpp"
#include "../include/Server.hpp"
#include "../include/Utils.hpp"

void signalHandler(int sig) {
    (void)sig;
    std::cout << "\nShutting down server..." << std::endl;
    exit(0);
}

void printUsage(const std::string& program_name) {
    std::cout << "Usage: " << program_name << " [configuration_file]" << std::endl;
    std::cout << "If no configuration file is provided, default configuration will be used." << std::endl;
}

int main(int argc, char* argv[]) {
    std::string config_file;
    
    // Parse command line arguments
    if (argc > 2) {
        std::cerr << "Error: Too many arguments" << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    if (argc == 2) {
        config_file = argv[1];
    } else {
        config_file = "conf/default.conf";
    }
    
    // Set up signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    try {
        // Load configuration
        Config config;
        if (Utils::fileExists(config_file)) {
            config.loadConfig(config_file);
        } else {
            std::cout << "Configuration file not found, using default configuration" << std::endl;
            config.loadDefaultConfig();
        }
        
        // Create and run server
        Server server(config);
        std::cout << "Starting webserver..." << std::endl;
        server.run();
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
} 