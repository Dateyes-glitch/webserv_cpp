#ifndef REQUEST_HPP
#define REQUEST_HPP

#include "webserv.hpp"

class Request {
private:
    std::string method;
    std::string uri;
    std::string version;
    std::map<std::string, std::string> headers;
    std::string body;
    std::string query_string;
    std::string path_info;
    bool is_chunked;
    size_t content_length;
    bool is_complete;
    std::string buffer;
    
    void parseRequestLine(const std::string& line);
    void parseHeader(const std::string& line);
    void parseChunkedBody(const std::string& data);
    std::string urlDecode(const std::string& str);

public:
    Request();
    ~Request();
    
    void parse(const std::string& raw_request);
    void appendData(const std::string& data);
    bool isComplete() const;
    void reset();
    
    // Getters
    const std::string& getMethod() const;
    const std::string& getUri() const;
    const std::string& getVersion() const;
    const std::map<std::string, std::string>& getHeaders() const;
    const std::string& getBody() const;
    const std::string& getQueryString() const;
    const std::string& getPathInfo() const;
    size_t getContentLength() const;
    bool isChunked() const;
    
    // Header helpers
    std::string getHeader(const std::string& name) const;
    bool hasHeader(const std::string& name) const;
    
    void print() const;
};

#endif 