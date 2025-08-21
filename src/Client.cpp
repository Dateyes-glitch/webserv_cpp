#include "../include/Client.hpp"
#include "../include/Utils.hpp"
#include <cstring>

Client::Client(int fd, const std::string& ip, int port) 
    : socket_fd(fd), buffer(""), is_connected(true), last_activity(time(0)), 
      client_ip(ip), client_port(port), send_offset(0) {
    Utils::setNonBlocking(fd);
}

Client::~Client() {
    if (socket_fd >= 0) {
        close(socket_fd);
    }
}

// Connection management
int Client::getSocketFd() const {
    return socket_fd;
}

bool Client::isConnected() const {
    return is_connected;
}

void Client::disconnect() {
    is_connected = false;
    if (socket_fd >= 0) {
        close(socket_fd);
        socket_fd = -1;
    }
}

time_t Client::getLastActivity() const {
    return last_activity;
}

void Client::updateActivity() {
    last_activity = time(0);
}

// I/O operations
bool Client::readData() {
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read = recv(socket_fd, buffer, sizeof(buffer) - 1, 0);
    
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        request.appendData(std::string(buffer, bytes_read));
        updateActivity();
        return true;
    } else if (bytes_read == 0) {
        // Client disconnected
        disconnect();
        return false;
    } else {
        // Error or would block
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            Utils::logError("Error reading from client: " + Utils::getErrorMessage(errno));
            disconnect();
            return false;
        }
        return true;
    }
}

bool Client::writeData() {
    if (response.isSent()) {
        return true;
    }
    
    std::string response_data = response.buildResponse();
    if (response_data.empty()) {
         Utils::logInfo("Response data is empty, nothing to send to client " + getClientInfo());
        return true;
    }
    
    // Calculate remaining data to send
    size_t total_length = response_data.length();
    size_t remaining = total_length - send_offset;
    
    if (remaining == 0) {
        // All data has been sent
        response.markAsSent();
        Utils::logInfo("All " + Utils::toString(total_length) + " bytes sent to client " + getClientInfo());
        return true;
    }
    
    Utils::logInfo("Attempting to send " + Utils::toString(remaining) + " of " + Utils::toString(total_length) + " bytes to client " + getClientInfo());
    
    // Send the remaining data starting from send_offset
    int bytes_sent = send(socket_fd, response_data.c_str() + send_offset, remaining, 0);
    
    if (bytes_sent > 0) {
        send_offset += bytes_sent;
        updateActivity();
        
        Utils::logInfo("Sent " + Utils::toString(bytes_sent) + " bytes, total sent: " + Utils::toString(send_offset) + "/" + Utils::toString(total_length) + " to client " + getClientInfo());
        
        // Check if we've sent everything
        if (send_offset >= total_length) {
            response.markAsSent();
            Utils::logInfo("All " + Utils::toString(total_length) + " bytes successfully sent to client " + getClientInfo());
        }
        
        return true;
    } else if (bytes_sent == 0) {
        disconnect();
        Utils::logInfo("Client disconnected during writeData for client " + getClientInfo());
        return false;
    } else {
        // Error or would block
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            Utils::logError("Error writing to client " + getClientInfo() + ": " + Utils::getErrorMessage(errno));
            disconnect();
            return false;
        }
        Utils::logInfo("WriteData would block for client " + getClientInfo() + ", retrying later. Sent so far: " + Utils::toString(send_offset) + "/" + Utils::toString(total_length));
        return true;
    }
}

bool Client::hasDataToSend() const {
    return !response.isSent();
}

// Request/Response handling
void Client::processRequest() {
    if (request.isComplete()) {
        // Request is complete, handle it
        handleRequest();
    }
}

bool Client::isRequestComplete() const {
    return request.isComplete();
}

void Client::reset() {
    request.reset();
    response.reset();
    buffer.clear();
    send_offset = 0; // Reset send offset for new request
    updateActivity();
}

// Client info
std::string Client::getClientInfo() const {
    return client_ip + ":" + Utils::toString(client_port);
}

// Timeout management
bool Client::isTimedOut(time_t timeout_seconds) const {
    return (time(0) - last_activity) > timeout_seconds;
}

// Private methods
void Client::parseRequest() {
    // This is handled in readData() by calling request.appendData()
}

void Client::handleRequest() {
    // This will be implemented in the Server class
    // The server will call this method to handle the request
}

void Client::sendResponse() {
    // This is handled in writeData()
}

// Access to request and response
Request& Client::getRequest() {
    return request;
}

Response& Client::getResponse() {
    return response;
}

const Request& Client::getRequest() const {
    return request;
}

const Response& Client::getResponse() const {
    return response;
} 