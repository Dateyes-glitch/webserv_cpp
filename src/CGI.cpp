#include "../include/CGI.hpp"
#include "../include/Utils.hpp"
#include <cstring>
#include <sys/wait.h>

CGI::CGI() : gateway_interface("CGI/1.1") {}

CGI::~CGI() {}

void CGI::setScriptPath(const std::string& path) {
    script_path = path;
    script_name = Utils::getFileName(path);
}

void CGI::setRequest(const Request& request) {
    request_method = request.getMethod();
    query_string = request.getQueryString();
    content_type = request.getHeader("Content-Type");
    content_length = request.getHeader("Content-Length");
    http_user_agent = request.getHeader("User-Agent");
    http_accept = request.getHeader("Accept");
    http_accept_language = request.getHeader("Accept-Language");
    http_accept_encoding = request.getHeader("Accept-Encoding");
    http_connection = request.getHeader("Connection");
    http_host = request.getHeader("Host");
    path_info = request.getPathInfo();
    request_uri = request.getUri();
    request_body = request.getBody();
}

void CGI::setDocumentRoot(const std::string& root) {
    document_root = root;
    path_translated = document_root + path_info;
}

void CGI::setServerInfo(const std::string& name, const std::string& port) {
    server_name = name;
    server_port = port;
    server_software = "webserv/1.0";
    server_protocol = "HTTP/1.1";
}

void CGI::setInterpreter(const std::string& interpreter) {
    interpreter_path = interpreter;
}

std::string CGI::execute() {
    if (!isValidScript(script_path)) {
        return "";
    }
    
    setupEnvironment();
    return executeScript();
}

bool CGI::canExecute(const std::string& filename) const {
    return Utils::isExecutable(filename);
}

// Static methods
std::string CGI::getScriptExtension(const std::string& filename) {
    return Utils::getScriptExtension(filename);
}

bool CGI::isCGIScript(const std::string& filename, const std::map<std::string, std::string>& cgi_extensions) {
    return Utils::isCGIScript(filename, cgi_extensions);
}

// Private methods
void CGI::setupEnvironment() {
    env_vars.clear();
    
    // Required CGI environment variables
    env_vars["GATEWAY_INTERFACE"] = gateway_interface;
    env_vars["SERVER_SOFTWARE"] = server_software;
    env_vars["SERVER_NAME"] = server_name;
    env_vars["SERVER_PROTOCOL"] = server_protocol;
    env_vars["SERVER_PORT"] = server_port;
    env_vars["REQUEST_METHOD"] = request_method;
    env_vars["PATH_INFO"] = path_info;
    env_vars["PATH_TRANSLATED"] = path_translated;
    env_vars["SCRIPT_NAME"] = script_name;
    env_vars["QUERY_STRING"] = query_string;
    env_vars["REMOTE_ADDR"] = "127.0.0.1"; // Default
    env_vars["REMOTE_HOST"] = "localhost"; // Default
    env_vars["DOCUMENT_ROOT"] = document_root;
    env_vars["REQUEST_URI"] = request_uri;
    
    // Optional CGI environment variables
    if (!content_type.empty()) {
        env_vars["CONTENT_TYPE"] = content_type;
    }
    if (!content_length.empty()) {
        env_vars["CONTENT_LENGTH"] = content_length;
    }
    if (!http_user_agent.empty()) {
        env_vars["HTTP_USER_AGENT"] = http_user_agent;
    }
    if (!http_accept.empty()) {
        env_vars["HTTP_ACCEPT"] = http_accept;
    }
    if (!http_accept_language.empty()) {
        env_vars["HTTP_ACCEPT_LANGUAGE"] = http_accept_language;
    }
    if (!http_accept_encoding.empty()) {
        env_vars["HTTP_ACCEPT_ENCODING"] = http_accept_encoding;
    }
    if (!http_connection.empty()) {
        env_vars["HTTP_CONNECTION"] = http_connection;
    }
    if (!http_host.empty()) {
        env_vars["HTTP_HOST"] = http_host;
    }
}

char** CGI::createEnvArray() {
    char** env_array = new char*[env_vars.size() + 1];
    int i = 0;
    
    for (std::map<std::string, std::string>::const_iterator it = env_vars.begin(); 
         it != env_vars.end(); ++it) {
        std::string env_var = it->first + "=" + it->second;
        env_array[i] = new char[env_var.length() + 1];
        std::strcpy(env_array[i], env_var.c_str());
        i++;
    }
    
    env_array[i] = NULL;
    return env_array;
}

void CGI::freeEnvArray(char** env) {
    for (int i = 0; env[i] != NULL; i++) {
        delete[] env[i];
    }
    delete[] env;
}

std::string CGI::executeScript() {
    int pipe_in[2];
    int pipe_out[2];
    
    if (pipe(pipe_in) == -1 || pipe(pipe_out) == -1) {
        Utils::logError("Failed to create pipes for CGI");
        return "";
    }
    
    pid_t pid = fork();
    if (pid == -1) {
        Utils::logError("Failed to fork for CGI execution");
        close(pipe_in[0]);
        close(pipe_in[1]);
        close(pipe_out[0]);
        close(pipe_out[1]);
        return "";
    }
    
    if (pid == 0) {
        // Child process
        close(pipe_in[1]);
        close(pipe_out[0]);
        
        // Redirect stdin and stdout
        dup2(pipe_in[0], STDIN_FILENO);
        dup2(pipe_out[1], STDOUT_FILENO);
        
        // Close unused file descriptors
        close(pipe_in[0]);
        close(pipe_out[1]);
        
        // Change to script directory
        std::string script_dir = Utils::getDirectory(script_path);
        if (!script_dir.empty()) {
            chdir(script_dir.c_str());
        }
        
        // Prepare environment
        char** env_array = createEnvArray();
        
        // Execute the script
        if (!interpreter_path.empty()) {
            // Use the specified interpreter
            // Since we changed to script directory, use just the filename
            std::string script_filename = Utils::getFileName(script_path);
            const char* args[] = {interpreter_path.c_str(), script_filename.c_str(), NULL};
            
            if (execve(interpreter_path.c_str(), (char* const*)args, env_array) == -1) {
                Utils::logError("Failed to execute CGI script with interpreter: " + interpreter_path + " " + script_filename + " - Error: " + Utils::getErrorMessage(errno));
                freeEnvArray(env_array);
                exit(1);
            }
        } else {
            // Try to execute the script directly (for executable scripts)
            std::string script_filename = Utils::getFileName(script_path);
            if (execve(script_filename.c_str(), NULL, env_array) == -1) {
                Utils::logError("Failed to execute CGI script: " + script_filename + " - Error: " + Utils::getErrorMessage(errno));
                freeEnvArray(env_array);
                exit(1);
            }
        }
        
        freeEnvArray(env_array);
        exit(0);
    } else {
        // Parent process
        close(pipe_in[0]);
        close(pipe_out[1]);
        
        // Send request body to CGI script
        if (!request_body.empty()) {
            ssize_t bytes_written = write(pipe_in[1], request_body.c_str(), request_body.length());
            if (bytes_written == -1) {
                Utils::logError("Error writing request body to CGI pipe: " + Utils::getErrorMessage(errno));
                close(pipe_in[1]); // Ensure pipe is closed on error
                close(pipe_out[0]); // Close read end of output pipe too
                waitpid(pid, NULL, 0); // Clean up child process
                return ""; // Indicate failure
            }
            // Optional: Handle partial writes if non-blocking pipes were used,
            // but for blocking pipes, -1 is the main error to catch.
        }
        close(pipe_in[1]);
        
        // Read response from CGI script
        std::string response;
        char buffer[BUFFER_SIZE];
        ssize_t bytes_read;
        
        while (true) { // Loop indefinitely until break conditions
            bytes_read = read(pipe_out[0], buffer, sizeof(buffer));
            
            if (bytes_read > 0) {
                response.append(buffer, bytes_read);
            } else if (bytes_read == 0) {
                // End of file (CGI script finished writing)
                break;
            } else { // bytes_read < 0
                // Error occurred during read
                if (errno != EAGAIN && errno != EWOULDBLOCK) { // Check for non-temporary errors
                    Utils::logError("Error reading response from CGI pipe: " + Utils::getErrorMessage(errno));
                    response.clear(); // Clear potentially incomplete response
                }
                break; // Exit loop on error or would block
            }
        }
        
        close(pipe_out[0]);
        
        // Wait for child process to finish
        int status;
        waitpid(pid, &status, 0);
        
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            return response;
        } else {
            Utils::logError("CGI script failed with exit code: " + Utils::toString(WEXITSTATUS(status)));
            return "";
        }
    }
}

bool CGI::isValidScript(const std::string& path) {
    return Utils::fileExists(path) && Utils::isExecutable(path);
} 