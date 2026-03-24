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


#include <stdint.h>
#include <map>
#include <string>
#include <vector>
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>

#include "./HttpRequest.h"
#include "./HttpUtils.h"
#include "./HttpConnection.h"

using std::map;
using std::string;
using std::vector;

namespace hw4 {

static const char *kHeaderEnd = "\r\n\r\n";
static const int kHeaderEndLen = 4;

bool HttpConnection::GetNextRequest(HttpRequest *const request) {
  // Use WrappedRead from HttpUtils.cc to read bytes from the files into
  // private buffer_ variable. Keep reading until:
  // 1. The connection drops
  // 2. You see a "\r\n\r\n" indicating the end of the request header.
  //
  // Hint: Try and read in a large amount of bytes each time you call
  // WrappedRead.
  //
  // After reading complete request header, use ParseRequest() to parse into
  // an HttpRequest and save to the output parameter request.
  //
  // Important note: Clients may send back-to-back requests on the same socket.
  // This means WrappedRead may also end up reading more than one request.
  // Make sure to save anything you read after "\r\n\r\n" in buffer_ for the
  // next time the caller invokes GetNextRequest()!

  // STEP 1:
  size_t pos = buffer_.find(kHeaderEnd);

  // If we don't have a complete request, keep reading
  while (pos == string::npos) {
    unsigned char buf[4096];  // Read in 4K at a time
    int bytes_read = WrappedRead(fd_, buf, sizeof(buf));
    if (bytes_read <= 0) {
      return false;  // Connection dropped or error occurred
    }
    buffer_.append(reinterpret_cast<const char*>(buf), bytes_read);
    pos = buffer_.find(kHeaderEnd);
  }

  // Extract the complete request (including the header end marker)
  string complete_request = buffer_.substr(0, pos + kHeaderEndLen);

  // Save any remaining data for the next request
  buffer_ = buffer_.substr(pos + kHeaderEndLen);

  *request = ParseRequest(complete_request);
  if (request->uri().empty()) {
    // If the request URI is empty, it means we couldn't parse a valid request.
    return false;
  }

  return true;
}

bool HttpConnection::WriteResponse(const HttpResponse &response) const {
  // We use a reinterpret_cast<> to cast between unrelated pointer types, and
  // a static_cast<> to perform a conversion from an unsigned type to its
  // corresponding signed one.
  string str = response.GenerateResponseString();
  int res = WrappedWrite(fd_,
                         reinterpret_cast<const unsigned char*>(str.c_str()),
                         str.length());

  if (res != static_cast<int>(str.length()))
    return false;
  return true;
}

HttpRequest HttpConnection::ParseRequest(const string &request) const {
  HttpRequest req("/");  // by default, get "/".

  // Plan for STEP 2:
  // 1. Split the request into different lines (split on "\r\n").
  // 2. Extract the URI from the first line and store it in req.URI.
  // 3. For the rest of the lines in the request, track the header name and
  //    value and store them in req.headers_ (e.g. HttpRequest::AddHeader).
  //
  // Hint: Take a look at HttpRequest.h for details about the HTTP header
  // format that you need to parse.
  //
  // You'll probably want to look up boost functions for:
  // - Splitting a string into lines on a "\r\n" delimiter
  // - Trimming whitespace from the end of a string
  // - Converting a string to lowercase.
  //
  // Note: If a header is malformed, skip that line.

  // STEP 2:
  vector<string> lines;
  boost::split(lines, request, boost::is_any_of("\r\n"));
  if (lines.empty()) {
    return req;  // No request lines found
  }

  vector<string> first_line_parts;
  boost::split(first_line_parts, lines[0], boost::is_any_of(" "));

  if (first_line_parts.size() >= 2) {
    req.set_uri(first_line_parts[1]);
  }

  for (size_t i = 1; i < lines.size(); ++i) {
    string line = lines[i];
    boost::trim(line);  // Remove leading and trailing whitespace
    if (line.empty()) {
      continue;  // Skip empty lines
    }

    size_t colon_pos = line.find(':');
    if (colon_pos == string::npos) {
      continue;  // Malformed header, skip it
    }

    string header_name = line.substr(0, colon_pos);
    string header_value = line.substr(colon_pos + 1);
    boost::trim(header_name);
    boost::trim(header_value);
    boost::to_lower(header_name);  // Convert header name to lowercase
    req.AddHeader(header_name, header_value);
  }
  return req;
}

}  // namespace hw4
