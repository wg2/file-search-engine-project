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

#include <dirent.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <signal.h>
#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <list>
#include <string>

#include "./ServerSocket.h"
#include "./HttpServer.h"
#include "./libhw3/FileIndexReader.h"

using std::cerr;
using std::cout;
using std::endl;
using std::list;
using std::string;
using hw3::FileIndexReader;

// Print out program usage, and exit() with EXIT_FAILURE.
static void Usage(char *prog_name);

// Parse command-line arguments to get port, path, and indices to use
// for your http333d server.
//
// Params:
// - argc: number of argumnets
// - argv: array of arguments
// - port: output parameter returning the port number to listen on
// - path: output parameter returning the directory with our static files
// - indices: output parameter returning the list of index file names
//
// Calls Usage() on failure. Possible errors include:
// - path is not a readable directory
// - index file names are readable
static void GetPortAndPath(int argc,
                           char **argv,
                           uint16_t *const port,
                           string *const path,
                           list<string> *const indices);

int main(int argc, char **argv) {
  // Print out welcome message.
  cout << "Welcome to http333d, the UW CSE333 web server!" << endl;
  cout << "  Copyright 2012 Steven Gribble" << endl;
  cout << "  http://www.cs.washington.edu/homes/gribble" << endl;
  cout << endl;
  cout << "initializing:" << endl;
  cout << "  parsing port number and static files directory..." << endl;

  // Ignore the SIGPIPE signal, otherwise we'll crash out if a client
  // disconnects unexpectedly.
  signal(SIGPIPE, SIG_IGN);

  // Get the port number and list of index files.
  uint16_t port_num;
  string static_dir;
  list<string> indices;
  GetPortAndPath(argc, argv, &port_num, &static_dir, &indices);
  cout << "    port: " << port_num << endl;
  cout << "    static file path: " << static_dir << endl;

  // Run the server.
  hw4::HttpServer hs(port_num, static_dir, indices);
  if (!hs.Run()) {
    cerr << "  server failed to run!?" << endl;
  }

  cout << "server completed!  Exiting." << endl;
  return EXIT_SUCCESS;
}


static void Usage(char *prog_name) {
  cerr << "Usage: " << prog_name << " port staticfiles_directory indices+";
  cerr << endl;
  exit(EXIT_FAILURE);
}

static void GetPortAndPath(int argc,
                           char **argv,
                           uint16_t *const port,
                           string *const path,
                           list<string> *const indices) {
  // Here are some considerations when implementing this function:
  // - There is a reasonable number of command line arguments
  // - The port number is reasonable
  // - The path (i.e., argv[2]) is a readable directory
  // - You have at least 1 index, and all indices are readable files

  // STEP 1:
  if (argc < 4) {
    Usage(argv[0]);
  }

  // Parse and validate port number
  char *endptr;
  int64_t port_long = strtol(argv[1], &endptr, 10);

  // Check if conversion was successful and port is in valid range
  if (*endptr != '\0' || port_long < 1024 || port_long > 65535) {
    Usage(argv[0]);
  }
  *port = static_cast<uint16_t>(port_long);

  // Validate that the directory is readable
  *path = string(argv[2]);
  struct stat path_stat;
  if (stat(path->c_str(), &path_stat) != 0 || !S_ISDIR(path_stat.st_mode)) {
    Usage(argv[0]);
  }

  // Check if directory is readable
  if (access(path->c_str(), R_OK) != 0) {
    Usage(argv[0]);
  }

  // Validate index files
  for (int i = 3; i < argc; i++) {
    string index_file = string(argv[i]);
    struct stat file_stat;

    // Check if file exists and is readable
    if (stat(index_file.c_str(), &file_stat) != 0 ||
        !S_ISREG(file_stat.st_mode)) {
      Usage(argv[0]);
    }

    hw3::FileIndexReader index_reader(index_file, true);

    indices->push_back(string(argv[i]));
  }
}

