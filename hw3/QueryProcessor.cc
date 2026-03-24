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
 * gannwil2@uw.edu
 */

#include "./QueryProcessor.h"

#include <iostream>
#include <algorithm>
#include <list>
#include <map>
#include <string>
#include <vector>

extern "C" {
  #include "./libhw1/CSE333.h"
}

using std::list;
using std::sort;
using std::string;
using std::vector;

namespace hw3 {

QueryProcessor::QueryProcessor(const list<string> &index_list, bool validate) {
  // Stash away a copy of the index list.
  index_list_ = index_list;
  array_len_ = index_list_.size();
  Verify333(array_len_ > 0);

  // Create the arrays of DocTableReader*'s. and IndexTableReader*'s.
  dtr_array_ = new DocTableReader*[array_len_];
  itr_array_ = new IndexTableReader*[array_len_];

  // Populate the arrays with heap-allocated DocTableReader and
  // IndexTableReader object instances.
  list<string>::const_iterator idx_iterator = index_list_.begin();
  for (int i = 0; i < array_len_; i++) {
    FileIndexReader fir(*idx_iterator, validate);
    dtr_array_[i] = fir.NewDocTableReader();
    itr_array_[i] = fir.NewIndexTableReader();
    idx_iterator++;
  }
}

QueryProcessor::~QueryProcessor() {
  // Delete the heap-allocated DocTableReader and IndexTableReader
  // object instances.
  Verify333(dtr_array_ != nullptr);
  Verify333(itr_array_ != nullptr);
  for (int i = 0; i < array_len_; i++) {
    delete dtr_array_[i];
    delete itr_array_[i];
  }

  // Delete the arrays of DocTableReader*'s and IndexTableReader*'s.
  delete[] dtr_array_;
  delete[] itr_array_;
  dtr_array_ = nullptr;
  itr_array_ = nullptr;
}

// This structure is used to store a index-file-specific query result.
typedef struct {
  DocID_t doc_id;  // The document ID within the index file.
  int rank;        // The rank of the result so far.
} IdxQueryResult;

vector<QueryProcessor::QueryResult>
QueryProcessor::ProcessQuery(const vector<string> &query) const {
  Verify333(query.size() > 0);

  // STEP 1.
  // (the only step in this file)
  vector<QueryProcessor::QueryResult> final_result;
  
  // Map to accumulate results across all indices: document_name -> rank
  std::map<string, int> document_ranks;
  
  // Process each index file
  for (int idx_file = 0; idx_file < array_len_; idx_file++) {
    // Map to store intermediate results for this index: doc_id -> rank
    std::map<DocID_t, int> index_results;
    
    // Process the first query word
    DocIDTableReader* first_word_reader = 
        itr_array_[idx_file]->LookupWord(query[0]);
    
    if (first_word_reader == nullptr) {
      // First word not found in this index, skip to next index
      continue;
    }
    
    // Get all documents containing the first word
    std::list<DocIDElementHeader> doc_list = first_word_reader->GetDocIDList();
    
    // Initialize results with first word
    for (const auto& doc_header : doc_list) {
      std::list<DocPositionOffset_t> positions;
      if (first_word_reader->LookupDocID(doc_header.doc_id, &positions)) {
        index_results[doc_header.doc_id] = positions.size();
      }
    }
    
    delete first_word_reader;
    
    // For multi-word queries, process remaining words
    for (size_t word_idx = 1; word_idx < query.size(); word_idx++) {
      DocIDTableReader* word_reader = 
          itr_array_[idx_file]->LookupWord(query[word_idx]);
      
      if (word_reader == nullptr) {
        // Word not found, no documents can match all query words
        index_results.clear();
        break;
      }
      
      // Check each document in current results
      auto it = index_results.begin();
      while (it != index_results.end()) {
        std::list<DocPositionOffset_t> positions;
        if (word_reader->LookupDocID(it->first, &positions)) {
          // Document contains this word, add to rank
          it->second += positions.size();
          ++it;
        } else {
          // Document doesn't contain this word, remove it
          it = index_results.erase(it);
        }
      }
      
      delete word_reader;
      
      // If no documents remain, break early
      if (index_results.empty()) {
        break;
      }
    }
    
    // Convert doc IDs to document names and accumulate in final results
    for (const auto& result : index_results) {
      string doc_name;
      if (dtr_array_[idx_file]->LookupDocID(result.first, &doc_name)) {
        document_ranks[doc_name] += result.second;
      }
    }
  }
  
  // Convert map to vector of QueryResult
  for (const auto& doc_rank : document_ranks) {
    QueryProcessor::QueryResult qr;
    qr.document_name = doc_rank.first;
    qr.rank = doc_rank.second;
    final_result.push_back(qr);
  }

  // Sort the final results.
  sort(final_result.begin(), final_result.end());
  return final_result;
}

}  // namespace hw3
