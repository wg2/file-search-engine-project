/*
 * Copyright ©2025 Hal Perkins.  All rights reserved.  Permission is
 * hereby granted to students registered for University of Washington
 * CSE 333 for use solely during Spring Quarter 2025 for purposes of
 * the course.  No other use, copying, distribution, or modification
 * is permitted without prior written consent. Copyrights for
 * third-party components of this work must be honored.  Instructors
 * interested in reusing these course materials should contact the
 * author.
 */

// Feature test macro for strtok_r (c.f., Linux Programming Interface p. 63)
#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>

#include "libhw1/CSE333.h"
#include "./CrawlFileTree.h"
#include "./DocTable.h"
#include "./MemIndex.h"

#define MAX_LENGTH 200

//////////////////////////////////////////////////////////////////////////////
// Helper function declarations, constants, etc
static void Usage(void);
static void ProcessQueries(DocTable *dt, MemIndex *mi);
static int GetNextLine(FILE *f, char **ret_str);


//////////////////////////////////////////////////////////////////////////////
// Main
int main(int argc, char **argv) {
  if (argc != 2) {
    Usage();
  }

  // Implement searchshell!  We're giving you very few hints
  // on how to do it, so you'll need to figure out an appropriate
  // decomposition into functions as well as implementing the
  // functions.  There are several major tasks you need to build:
  //
  //  - Crawl from a directory provided by argv[1] to produce and index
  //  - Prompt the user for a query and read the query from stdin, in a loop
  //  - Split a query into words (check out strtok_r)
  //  - Process a query against the index and print out the results
  //
  // When searchshell detects end-of-file on stdin (cntrl-D from the
  // keyboard), searchshell should free all dynamically allocated
  // memory and any other allocated resources and then exit.
  //
  // Note that you should make sure the fomatting of your
  // searchshell output exactly matches our solution binaries
  // to get full points on this part.
  DocTable *dt;
  MemIndex *mi;
  char *dir = argv[1];
  printf("Crawling directory %s...\n", dir);
  if (!CrawlFileTree(dir, &dt, &mi)) {
    Usage();
  }

  ProcessQueries(dt, mi);
  MemIndex_Free(mi);
  DocTable_Free(dt);

  return EXIT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////////
// Helper function definitions

static void Usage(void) {
  fprintf(stderr, "Usage: ./searchshell <docroot>\n");
  fprintf(stderr,
          "where <docroot> is an absolute or relative " \
          "path to a directory to build an index under.\n");
  exit(EXIT_FAILURE);
}

static void ProcessQueries(DocTable *dt, MemIndex *mi) {
  while (true) {
    char *query = NULL;
    if (!GetNextLine(stdin, &query)) {
      printf("Exiting searchshell.\n");
      return;
    }

    for (int i = 0; i < strlen(query); i++) {
      query[i] = tolower(query[i]);
    }

    query[strlen(query) - 1] = '\0';
    char** words = (char**) malloc(MAX_LENGTH);
    char* saved;
    
    words[0] = strtok_r(query, " ", &saved);
    int i = 1;

    while ((words[i] = strtok_r(NULL, " ", &saved))) {
      i++;
    }

    LinkedList *results = MemIndex_Search(mi, words, i);
    if (results == NULL) {
      free(query);
      free(words);
      continue;
    }

    LLIterator *it = LLIterator_Allocate(results);
    if (it == NULL) {
      free(query);
      free(words);
      LinkedList_Free(results, free);
      continue;
    }

    while (LLIterator_IsValid(it)) {
      SearchResult *sr;
      LLIterator_Get(it, (LLPayload_t*) &sr);

      DocID_t docID = sr->doc_id;
      int rank = sr->rank;
      char *doc_name = DocTable_GetDocName(dt, docID);
      printf("%s (%d)\n", doc_name, rank);

      
      LLIterator_Next(it);
    }

    LLIterator_Free(it);
    LinkedList_Free(results, free);
    free(query);
    free(words);
  }
}

static int GetNextLine(FILE *f, char **ret_str) {
  // return -1;  // you may need to change this return value
  printf("Enter a query:\n");
  char* query = fgets(*ret_str, MAX_LENGTH, f);
  if (query == NULL) {
    return false;
  }
  return true;
}
