#ifndef WEBSERV_HPP
#define WEBSERV_HPP

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cerrno>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <dirent.h>

#define MAX_CLIENTS 1000
#define BUFFER_SIZE 4096
#define DEFAULT_PORT 8080
#define DEFAULT_HOST "127.0.0.1"

// HTTP Status Codes
#define HTTP_OK 200
#define HTTP_CREATED 201
#define HTTP_NO_CONTENT 204
#define HTTP_MOVED_PERMANENTLY 301
#define HTTP_FOUND 302
#define HTTP_BAD_REQUEST 400
#define HTTP_UNAUTHORIZED 401
#define HTTP_FORBIDDEN 403
#define HTTP_NOT_FOUND 404
#define HTTP_METHOD_NOT_ALLOWED 405
#define HTTP_REQUEST_ENTITY_TOO_LARGE 413
#define HTTP_INTERNAL_SERVER_ERROR 500
#define HTTP_NOT_IMPLEMENTED 501
#define HTTP_BAD_GATEWAY 502
#define HTTP_SERVICE_UNAVAILABLE 503

// HTTP Methods
#define METHOD_GET "GET"
#define METHOD_POST "POST"
#define METHOD_DELETE "DELETE"

// Content Types
#define CONTENT_TYPE_HTML "text/html"
#define CONTENT_TYPE_CSS "text/css"
#define CONTENT_TYPE_JS "application/javascript"
#define CONTENT_TYPE_JSON "application/json"
#define CONTENT_TYPE_PLAIN "text/plain"
#define CONTENT_TYPE_OCTET "application/octet-stream"

struct Location {
    std::string path;
    std::string root;
    std::string index;
    std::string upload_path;
    bool directory_listing;
    std::vector<std::string> allowed_methods;
    std::string redirect;
    std::map<std::string, std::string> cgi_extensions;
};

struct ServerConfig {
    std::string host;
    int port;
    std::string server_name;
    size_t max_body_size;
    std::map<int, std::string> error_pages;
    std::vector<Location> locations;
};

class Config;
class Server;
class Request;
class Response;
class Client;
class CGI;

#endif 