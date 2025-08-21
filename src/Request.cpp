#include "../include/Request.hpp"
#include "../include/Utils.hpp"
#include <sstream>
#include <algorithm>

Request::Request() : is_chunked(false), content_length(0), is_complete(false) {}

Request::~Request() {}

void Request::parse(const std::string& raw_request) {
    reset();
    
    std::istringstream stream(raw_request);
    std::string line;
    bool headers_complete = false;
    
    // Parse request line
    if (std::getline(stream, line)) {
        parseRequestLine(line);
    }
    
    // Parse headers
    while (std::getline(stream, line) && !headers_complete) {
        if (line == "\r" || line.empty()) {
            headers_complete = true;
            break;
        }
        parseHeader(line);
    }
    
    // Parse body
    std::string body_part;
    while (std::getline(stream, body_part)) {
        body += body_part + "\n";
    }
    
    // Remove trailing newline
    if (!body.empty() && body[body.length() - 1] == '\n') {
        body = body.substr(0, body.length() - 1);
    }
    
    // Handle chunked transfer encoding
    if (is_chunked) {
        parseChunkedBody(body);
    }
    
    is_complete = true;
}

void Request::appendData(const std::string& data) {
    buffer += data;
    
    // Check if we have complete headers
    size_t header_end = buffer.find("\r\n\r\n");
    if (header_end == std::string::npos) {
        return; // Incomplete headers
    }
    
    std::string headers_part = buffer.substr(0, header_end);
    std::string body_part = buffer.substr(header_end + 4);
    
    // Parse headers
    std::istringstream header_stream(headers_part);
    std::string line;
    
    // Parse request line
    if (std::getline(header_stream, line)) {
        parseRequestLine(line);
    }
    
    // Parse header lines
    while (std::getline(header_stream, line)) {
        if (!line.empty() && line != "\r") {
            parseHeader(line);
        }
    }
    
    // Check if we have complete body
    if (is_chunked) {
        // For chunked encoding, we need to parse the entire body
        body = body_part;
        parseChunkedBody(body);
        is_complete = true;
    } else if (content_length > 0) {
        // For content-length, check if we have the complete body
        if (body_part.length() >= content_length) {
            body = body_part.substr(0, content_length);
            is_complete = true;
        } else {
            body = body_part;
        }
    } else {
        // No body expected
        is_complete = true;
    }
}

void Request::parseRequestLine(const std::string& line) {
    std::vector<std::string> parts = Utils::split(line, ' ');
    if (parts.size() >= 3) {
        method = parts[0];
        
        // Parse URI and query string
        std::string full_uri = parts[1];
        size_t query_pos = full_uri.find('?');
        if (query_pos != std::string::npos) {
            uri = full_uri.substr(0, query_pos);
            query_string = full_uri.substr(query_pos + 1);
        } else {
            uri = full_uri;
        }
        
        version = parts[2];
    }
}

void Request::parseHeader(const std::string& line) {
    size_t colon_pos = line.find(':');
    if (colon_pos != std::string::npos) {
        std::string name = Utils::trim(line.substr(0, colon_pos));
        std::string value = Utils::trim(line.substr(colon_pos + 1));
        
        // Remove \r if present
        if (!value.empty() && value[value.length() - 1] == '\r') {
            value = value.substr(0, value.length() - 1);
        }
        
        headers[Utils::toLower(name)] = value;
        
        // Set special flags based on headers
        if (Utils::toLower(name) == "content-length") {
            content_length = std::atoi(value.c_str());
        } else if (Utils::toLower(name) == "transfer-encoding" && 
                   Utils::toLower(value) == "chunked") {
            is_chunked = true;
        }
    }
}

void Request::parseChunkedBody(const std::string& data) {
    std::istringstream stream(data);
    std::string line;
    std::string decoded_body;
    
    while (std::getline(stream, line)) {
        // Remove \r if present
        if (!line.empty() && line[line.length() - 1] == '\r') {
            line = line.substr(0, line.length() - 1);
        }
        
        if (line.empty()) continue;
        
        // Parse chunk size
        size_t chunk_size;
        std::istringstream size_stream(line);
        size_stream >> std::hex >> chunk_size;
        
        if (chunk_size == 0) {
            break; // End of chunks
        }
        
        // Read chunk data
        std::string chunk_data;
        for (size_t i = 0; i < chunk_size; ++i) {
            char c;
            if (stream.get(c)) {
                chunk_data += c;
            }
        }
        
        decoded_body += chunk_data;
        
        // Skip \r\n after chunk
        std::getline(stream, line);
    }
    
    body = decoded_body;
}

std::string Request::urlDecode(const std::string& str) {
    return Utils::urlDecode(str);
}

bool Request::isComplete() const {
    return is_complete;
}

void Request::reset() {
    method.clear();
    uri.clear();
    version.clear();
    headers.clear();
    body.clear();
    query_string.clear();
    path_info.clear();
    is_chunked = false;
    content_length = 0;
    is_complete = false;
}

// Getters
const std::string& Request::getMethod() const {
    return method;
}

const std::string& Request::getUri() const {
    return uri;
}

const std::string& Request::getVersion() const {
    return version;
}

const std::map<std::string, std::string>& Request::getHeaders() const {
    return headers;
}

const std::string& Request::getBody() const {
    return body;
}

const std::string& Request::getQueryString() const {
    return query_string;
}

const std::string& Request::getPathInfo() const {
    return path_info;
}

size_t Request::getContentLength() const {
    return content_length;
}

bool Request::isChunked() const {
    return is_chunked;
}

// Header helpers
std::string Request::getHeader(const std::string& name) const {
    std::map<std::string, std::string>::const_iterator it = headers.find(Utils::toLower(name));
    if (it != headers.end()) {
        return it->second;
    }
    return "";
}

bool Request::hasHeader(const std::string& name) const {
    return headers.find(Utils::toLower(name)) != headers.end();
}

void Request::print() const {
    std::cout << "Request:" << std::endl;
    std::cout << "  Method: " << method << std::endl;
    std::cout << "  URI: " << uri << std::endl;
    std::cout << "  Version: " << version << std::endl;
    std::cout << "  Query String: " << query_string << std::endl;
    std::cout << "  Headers:" << std::endl;
    
    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); 
         it != headers.end(); ++it) {
        std::cout << "    " << it->first << ": " << it->second << std::endl;
    }
    
    std::cout << "  Body Length: " << body.length() << std::endl;
    std::cout << "  Is Complete: " << (is_complete ? "Yes" : "No") << std::endl;
} 