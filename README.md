# Webserv - HTTP Server in C++98

A simple HTTP server implementation in C++98 that supports HTTP/1.1 protocol with non-blocking I/O using poll().

## Features

- **HTTP/1.1 compliant** - Supports standard HTTP methods (GET, POST, DELETE)
- **Non-blocking I/O** - Uses poll() for efficient event handling
- **Static file serving** - Serve HTML, CSS, JavaScript, images, and other static files
- **Directory listing** - Auto-index for directories (configurable)
- **CGI support** - Execute PHP and Python scripts
- **File uploads** - Handle POST requests for file uploads
- **Custom error pages** - Configurable 404, 403, 500 error pages
- **Configuration file** - NGINX-style configuration
- **Multiple ports** - Listen on multiple ports simultaneously

## Requirements

- C++98 compatible compiler (g++, clang++)
- POSIX-compliant system (Linux, macOS)
- Python 3 (for CGI scripts)
- PHP-CGI (optional, for PHP CGI scripts)

## Building

```bash
make
```

This will create the `webserv` executable.

## Usage

### Basic Usage

```bash
./webserv [configuration_file]
```

If no configuration file is provided, the server will use the default configuration at `conf/default.conf`.

### Example

```bash
./webserv conf/default.conf
```

## Configuration

The configuration file uses an NGINX-style syntax:

```nginx
server {
    listen 0.0.0.0:8080;
    server_name webserv;
    client_max_body_size 1048576;
    
    error_page 404 /404.html;
    error_page 403 /403.html;
    error_page 500 /500.html;
    
    location / {
        root ./www;
        index index.html;
        autoindex off;
        allowed_methods GET POST DELETE;
        
        cgi .php /usr/bin/php-cgi;
        cgi .py /usr/bin/python3;
    }
    
    location /upload {
        root ./www;
        upload_path ./www/uploads;
        allowed_methods POST;
    }
    
    location /cgi-bin {
        root ./www;
        autoindex on;
        allowed_methods GET POST;
        
        cgi .php /usr/bin/php-cgi;
        cgi .py /usr/bin/python3;
    }
}
```

### Configuration Directives

- `listen` - Host and port to listen on
- `server_name` - Server name
- `client_max_body_size` - Maximum request body size in bytes
- `error_page` - Custom error page for specific HTTP status codes
- `location` - URL path configuration block
  - `root` - Document root directory
  - `index` - Default index file
  - `autoindex` - Enable/disable directory listing (on/off)
  - `allowed_methods` - Allowed HTTP methods
  - `upload_path` - Directory for file uploads
  - `cgi` - CGI script extension and interpreter mapping

## Testing

### Using curl

```bash
# Test basic GET request
curl http://localhost:8080/

# Test static file serving
curl http://localhost:8080/test.html

# Test CGI script
curl http://localhost:8080/cgi-bin/test.py

# Test POST request
curl -X POST http://localhost:8080/upload

# Test DELETE request
curl -X DELETE http://localhost:8080/test.html

# Test 404 error
curl http://localhost:8080/nonexistent
```

### Using a web browser

Open your browser and navigate to:
- `http://localhost:8080/` - Main page
- `http://localhost:8080/test.html` - Test page
- `http://localhost:8080/cgi-bin/test.py` - CGI test
- `http://localhost:8080/cgi-bin/` - Directory listing

## Project Structure

```
webserv/
├── Makefile
├── README.md
├── conf/
│   └── default.conf
├── include/
│   ├── webserv.hpp
│   ├── Config.hpp
│   ├── Request.hpp
│   ├── Response.hpp
│   ├── Client.hpp
│   ├── Server.hpp
│   ├── CGI.hpp
│   └── Utils.hpp
├── src/
│   ├── main.cpp
│   ├── Config.cpp
│   ├── Request.cpp
│   ├── Response.cpp
│   ├── Client.cpp
│   ├── Server.cpp
│   ├── CGI.cpp
│   └── Utils.cpp
└── www/
    ├── index.html
    ├── test.html
    ├── 404.html
    ├── 403.html
    ├── 500.html
    └── cgi-bin/
        └── test.py
```

## Implementation Details

### Architecture

The server uses a multi-threaded architecture with non-blocking I/O:

1. **Main Server** - Manages server sockets and client connections
2. **Client Handler** - Handles individual client connections
3. **Request Parser** - Parses HTTP requests
4. **Response Generator** - Generates HTTP responses
5. **CGI Executor** - Executes CGI scripts
6. **Configuration Parser** - Parses configuration files

### Key Components

- **Server** - Main server class that manages the event loop
- **Client** - Represents a client connection
- **Request** - HTTP request parser and handler
- **Response** - HTTP response generator
- **Config** - Configuration file parser
- **CGI** - Common Gateway Interface executor
- **Utils** - Utility functions

### HTTP Methods Supported

- **GET** - Retrieve resources
- **POST** - Submit data and file uploads
- **DELETE** - Delete resources

### Error Handling

The server handles various error conditions:
- 400 Bad Request
- 401 Unauthorized
- 403 Forbidden
- 404 Not Found
- 405 Method Not Allowed
- 413 Request Entity Too Large
- 500 Internal Server Error
- 501 Not Implemented
- 502 Bad Gateway
- 503 Service Unavailable

## Makefile Targets

- `make` or `make all` - Build the project
- `make clean` - Remove object files
- `make fclean` - Remove object files and executable
- `make re` - Rebuild the project

## Limitations

- Only supports HTTP/1.1 (no HTTP/2)
- Limited CGI support (PHP and Python only)
- Basic file upload implementation
- No SSL/TLS support
- No virtual hosting

## Contributing

This is a learning project. Feel free to fork and improve it!

## License

This project is for educational purposes. 