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

#include <stdint.h>     // for uint32_t, etc.
#include <sstream>      // for std::stringstream

#include "./DocTableReader.h"
#include "./LayoutStructs.h"

extern "C" {
  #include "libhw1/CSE333.h"
}

using std::string;
using std::stringstream;

namespace hw3 {

// The constructor for DocTableReader calls the constructor
// of HashTableReader(), its superclass. The superclass takes
// care of taking ownership of f and using it to extract and
// cache the number of buckets within the table.
DocTableReader::DocTableReader(FILE *f, IndexFileOffset_t offset)
  : HashTableReader(f, offset) { }

bool DocTableReader::LookupDocID(const DocID_t &doc_id,
                                 string *ret_str) const {
  // Use the base class's "LookupElementPositions" function to
  // walk through the doctable and get back a list of offsets
  // to elements in the bucket for this docID.
  auto elements = LookupElementPositions(doc_id);

  // If the list is empty, we're done.
  if (elements.empty())
    return false;

  // Iterate through the elements, looking for our docID.
  for (IndexFileOffset_t &curr_el_offset : elements) {
    // STEP 1.
    // Slurp the next docid out of the element.
    DoctableElementHeader curr_header;
    Verify333(fseek(file_, curr_el_offset, SEEK_SET) == 0);
    Verify333(fread(&curr_header, sizeof(DoctableElementHeader),
                                                 1, file_) == 1);
    curr_header.ToHostFormat();

    // Is it a match?
    if (curr_header.doc_id == doc_id) {
      // Yes!  Extract the filename, using a stringstream and its "<<"
      // operator, fread()'ing a character at a time.
      stringstream ss;
      for (int i = 0; i < curr_header.file_name_bytes; i++) {
        uint8_t next_char;

        Verify333(fread(&next_char, sizeof(uint8_t), 1, file_) == 1);
        ss << next_char;
      }

      // STEP 2.
      // Using the str() method of ss to extract a std::string object,
      // and return it through the output parameter ret_str.  Return
      // true.
      *ret_str = ss.str();
      Verify333(!ret_str->empty());
      Verify333(ret_str->size() == static_cast<size_t>(
                              curr_header.file_name_bytes));


      return true;
    }
  }

  // We failed to find a matching docID, so return false.
  return false;
}

}  // namespace hw3
