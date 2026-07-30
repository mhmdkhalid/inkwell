#pragma once

#include "core/Note.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace inkwell {

// One entry in a term's posting list: "this term occurs `termFrequency` times
// in the note `noteId`".
struct Posting {
    NoteId noteId = 0;
    int termFrequency = 0;
};

// An inverted index maps each term to the list of notes containing it.
//
// The naive alternative is to scan every note on every keystroke, which is
// O(total text). Here, looking a term up costs O(log V) in the number of
// distinct terms, and then we only touch notes that actually match.
//
// Why std::map and not std::unordered_map:
//   unordered_map would give O(1) lookup instead of O(log V), which is faster
//   for exact matches. But it stores terms in no particular order, and this app
//   needs prefix search for search-as-you-type -- "inde" has to find "index"
//   while the user is still typing. std::map keeps terms sorted, so every term
//   sharing a prefix forms one contiguous range that lower_bound() jumps
//   straight to. Ordered iteration is worth more here than constant-time lookup.
class InvertedIndex {
public:
    // Indexes `text` under `id`. Safe to call again for the same id: the note is
    // removed first, so re-indexing an edited note never leaves stale postings.
    void addNote(NoteId id, const std::string& text);

    void removeNote(NoteId id);

    // Drops everything. Used when rebuilding the index from storage.
    void clear();

    // Exact term lookup. Returns nullptr when the term appears in no note.
    const std::vector<Posting>* postingsFor(const std::string& term) const;

    // Every note containing at least one term starting with `prefix`, with the
    // frequencies of all such terms summed per note.
    std::vector<Posting> postingsForPrefix(const std::string& prefix) const;

    std::size_t documentCount() const { return docLengths_.size(); }
    std::size_t termCount() const { return index_.size(); }

    // Total token count of a note; 0 if unknown. Used to normalise term
    // frequency so that long notes do not outrank short ones automatically.
    int documentLength(NoteId id) const;

private:
    std::map<std::string, std::vector<Posting>> index_;
    std::map<NoteId, int> docLengths_;

    // Which terms each note contributed. Without this, removing a note would
    // mean scanning the whole vocabulary to find its postings -- O(V). With it,
    // removal only touches the terms that note actually used.
    std::map<NoteId, std::vector<std::string>> noteTerms_;
};

} // namespace inkwell
