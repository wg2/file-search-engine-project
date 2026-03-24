/*
 * Copyright ©2025 Hal Perkins.  All rights reserved.  Permission is
 * hereby granted to students registered for University of Washington
 * CSE 333 for use solely during Spring Quarter 2025 for purposes of
 * the course.  No other use, copying, distribution, or modification
 * is permitted without prior written consent. Copyrights for
 * third-party components of this work must be honored.  Instructors
 * interested in reusing these course materials should contact the
 * author.
 * Will Gannon
 * gannwil2@cs.washington.edu
 */

#include <stdio.h>       // for snprintf()
#include <unistd.h>      // for close(), fcntl()
#include <sys/types.h>   // for socket(), getaddrinfo(), etc.
#include <sys/socket.h>  // for socket(), getaddrinfo(), etc.
#include <arpa/inet.h>   // for inet_ntop()
#include <netdb.h>       // for getaddrinfo()
#include <errno.h>       // for errno, used by strerror()
#include <string.h>      // for memset, strerror()
#include <iostream>      // for std::cerr, etc.
#include <string>        // for std::string

#include "./ServerSocket.h"

extern "C" {
  #include "libhw1/CSE333.h"
}

using std::string;

namespace hw4 {

ServerSocket::ServerSocket(uint16_t port) {
  port_ = port;
  listen_sock_fd_ = -1;
}

ServerSocket::~ServerSocket() {
  // Close the listening socket if it's not zero.  The rest of this
  // class will make sure to zero out the socket if it is closed
  // elsewhere.
  if (listen_sock_fd_ != -1)
    close(listen_sock_fd_);
  listen_sock_fd_ = -1;
}

bool ServerSocket::BindAndListen(int ai_family, int *const listen_fd) {
  // Use "getaddrinfo," "socket," "bind," and "listen" to
  // create a listening socket on port port_.  Return the
  // listening socket through the output parameter "listen_fd"
  // and set the ServerSocket data member "listen_sock_fd_"

  // STEP 1:
  struct addrinfo hints, *res;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = ai_family;  // AF_INET, AF_INET6, or AF_UNSPEC
  hints.ai_socktype = SOCK_STREAM;  // TCP socket
  hints.ai_flags = AI_PASSIVE;  // fill in my IP address

  int status = getaddrinfo(nullptr, std::to_string(port_).c_str(),
                                                        &hints, &res);
  if (status != 0) {
    std::cerr << "getaddrinfo error: " << gai_strerror(status) << std::endl;
    return false;
  }

  // Create the socket
  listen_sock_fd_ = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
  if (listen_sock_fd_ == -1) {
    std::cerr << "socket error: " << strerror(errno) << std::endl;
    freeaddrinfo(res);
    return false;
  }

  if (bind(listen_sock_fd_, res->ai_addr, res->ai_addrlen) == -1) {
    std::cerr << "bind error: " << strerror(errno) << std::endl;
    close(listen_sock_fd_);
    freeaddrinfo(res);
    return false;
  }

  if (listen(listen_sock_fd_, SOMAXCONN) == -1) {
    std::cerr << "listen error: " << strerror(errno) << std::endl;
    close(listen_sock_fd_);
    freeaddrinfo(res);
    return false;
  }


  *listen_fd = listen_sock_fd_;
  sock_family_ = res->ai_family;  // Store the socket family for later use
  freeaddrinfo(res);
  std::cout << "Server listening on port " << port_ << std::endl;

  return true;
}

bool ServerSocket::Accept(int *const accepted_fd,
                          string *const client_addr,
                          uint16_t *const client_port,
                          string *const client_dns_name,
                          string *const server_addr,
                          string *const server_dns_name) const {
  // STEP 2:
  struct sockaddr_storage client_sockaddr, server_sockaddr;
  socklen_t client_sockaddr_len = sizeof(client_sockaddr);
  socklen_t server_sockaddr_len = sizeof(server_sockaddr);

  // Accept the connection
  int client_fd = accept(listen_sock_fd_,
                        reinterpret_cast<struct sockaddr*>(&client_sockaddr),
                        &client_sockaddr_len);
  if (client_fd == -1) {
    std::cerr << "accept error: " << strerror(errno) << std::endl;
    return false;
  }

  // Get server address information
  if (getsockname(client_fd,
                  reinterpret_cast<struct sockaddr*>(&server_sockaddr),
                  &server_sockaddr_len) == -1) {
    std::cerr << "getsockname error: " << strerror(errno) << std::endl;
    close(client_fd);
    return false;
  }

  // Convert client address to string
  char client_addr_str[INET6_ADDRSTRLEN];
  void* client_addr_ptr;
  if (client_sockaddr.ss_family == AF_INET) {
    struct sockaddr_in* ipv4 = reinterpret_cast<struct sockaddr_in*>(
                                                      &client_sockaddr);
    client_addr_ptr = &(ipv4->sin_addr);
    *client_port = ntohs(ipv4->sin_port);
  } else if (client_sockaddr.ss_family == AF_INET6) {
    struct sockaddr_in6* ipv6 = reinterpret_cast<struct sockaddr_in6*>(
                                                          &client_sockaddr);
    client_addr_ptr = &(ipv6->sin6_addr);
    *client_port = ntohs(ipv6->sin6_port);
  } else {
    std::cerr << "Unknown address family" << std::endl;
    close(client_fd);
    return false;
  }

  if (inet_ntop(client_sockaddr.ss_family, client_addr_ptr,
                client_addr_str, INET6_ADDRSTRLEN) == nullptr) {
    std::cerr << "inet_ntop error for client: " << strerror(errno) << std::endl;
    close(client_fd);
    return false;
  }
  *client_addr = string(client_addr_str);

  // Convert server address to string
  char server_addr_str[INET6_ADDRSTRLEN];
  void* server_addr_ptr;
  if (server_sockaddr.ss_family == AF_INET) {
    struct sockaddr_in* ipv4 = reinterpret_cast<struct sockaddr_in*>(
                                                        &server_sockaddr);
    server_addr_ptr = &(ipv4->sin_addr);
  } else if (server_sockaddr.ss_family == AF_INET6) {
    struct sockaddr_in6* ipv6 = reinterpret_cast<struct sockaddr_in6*>(
                                                        &server_sockaddr);
    server_addr_ptr = &(ipv6->sin6_addr);
  } else {
    std::cerr << "Unknown server address family" << std::endl;
    close(client_fd);
    return false;
  }

  if (inet_ntop(server_sockaddr.ss_family, server_addr_ptr,
                server_addr_str, INET6_ADDRSTRLEN) == nullptr) {
    std::cerr << "inet_ntop error for server: " << strerror(errno) << std::endl;
    close(client_fd);
    return false;
  }
  *server_addr = string(server_addr_str);

  // Perform reverse DNS lookup for client
  char client_hostname[NI_MAXHOST];
  int client_dns_result = getnameinfo(
        reinterpret_cast<struct sockaddr*>(&client_sockaddr),
                                     client_sockaddr_len,
                                     client_hostname, NI_MAXHOST,
                                     nullptr, 0, 0);
  if (client_dns_result == 0) {
    *client_dns_name = string(client_hostname);
  } else {
    *client_dns_name = *client_addr;  // Use IP address if DNS lookup fails
  }

  // Perform reverse DNS lookup for server
  char server_hostname[NI_MAXHOST];
  int server_dns_result = getnameinfo(
          reinterpret_cast<struct sockaddr*>(&server_sockaddr),
                                     server_sockaddr_len,
                                     server_hostname, NI_MAXHOST,
                                     nullptr, 0, 0);
  if (server_dns_result == 0) {
    *server_dns_name = string(server_hostname);
  } else {
    *server_dns_name = *server_addr;  // Use IP address if DNS lookup fails
  }

  *accepted_fd = client_fd;
  return true;
}

}  // namespace hw4
