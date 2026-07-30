#pragma once

#include "core/InvertedIndex.h"

#include <string>
#include <vector>

namespace inkwell {

struct SearchResult {
    NoteId noteId = 0;
    double score = 0.0;
};

// Turns a query string into a ranked list of notes.
//
// Matching is AND: a note must contain every term in the query. The final term
// is matched as a prefix, so results update usefully while the user is still
// mid-word.
//
// Ranking is TF-IDF:
//   TF  -- how often the term appears in that note, divided by the note's
//          length, so a long note does not win merely by being long.
//   IDF -- how rare the term is across all notes. A word in almost every note
//          says little about which note you want; a word in only two notes says
//          a great deal. IDF makes the rare word dominate the score.
class SearchEngine {
public:
    explicit SearchEngine(const InvertedIndex& index);

    std::vector<SearchResult> search(const std::string& query) const;

private:
    const InvertedIndex& index_;
};

} // namespace inkwell
