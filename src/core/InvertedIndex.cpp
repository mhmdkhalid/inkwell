#include "core/InvertedIndex.h"

#include "core/Tokenizer.h"

#include <algorithm>

namespace inkwell {

void InvertedIndex::addNote(NoteId id, const std::string& text) {
    // Re-indexing an edited note must not leave its old postings behind.
    removeNote(id);

    const std::vector<std::string> tokens = Tokenizer::tokenize(text);

    // Collapse the token list into term -> occurrences first, so each term
    // contributes exactly one posting rather than one per occurrence.
    std::map<std::string, int> frequencies;
    for (const std::string& token : tokens) {
        ++frequencies[token];
    }

    std::vector<std::string>& terms = noteTerms_[id];
    terms.reserve(frequencies.size());

    for (const auto& entry : frequencies) {
        index_[entry.first].push_back(Posting{id, entry.second});
        terms.push_back(entry.first);
    }

    // Recorded even when the note is empty, so it still counts as a document
    // for the IDF calculation in SearchEngine.
    docLengths_[id] = static_cast<int>(tokens.size());
}

void InvertedIndex::removeNote(NoteId id) {
    const auto noteIt = noteTerms_.find(id);
    if (noteIt == noteTerms_.end()) {
        return;
    }

    for (const std::string& term : noteIt->second) {
        const auto termIt = index_.find(term);
        if (termIt == index_.end()) {
            continue;
        }

        std::vector<Posting>& postings = termIt->second;
        postings.erase(std::remove_if(postings.begin(), postings.end(),
                                      [id](const Posting& p) { return p.noteId == id; }),
                       postings.end());

        // A term nothing refers to any more would otherwise inflate the
        // vocabulary size and skew IDF.
        if (postings.empty()) {
            index_.erase(termIt);
        }
    }

    noteTerms_.erase(noteIt);
    docLengths_.erase(id);
}

void InvertedIndex::clear() {
    index_.clear();
    docLengths_.clear();
    noteTerms_.clear();
}

const std::vector<Posting>* InvertedIndex::postingsFor(const std::string& term) const {
    const auto it = index_.find(term);
    return it == index_.end() ? nullptr : &it->second;
}

std::vector<Posting> InvertedIndex::postingsForPrefix(const std::string& prefix) const {
    // Terms are sorted, so everything starting with `prefix` sits in one
    // contiguous block beginning at lower_bound(prefix). We walk forward until
    // a term no longer carries the prefix, and stop -- no full scan.
    std::map<NoteId, int> merged;

    for (auto it = index_.lower_bound(prefix); it != index_.end(); ++it) {
        if (it->first.compare(0, prefix.size(), prefix) != 0) {
            break;
        }
        for (const Posting& posting : it->second) {
            merged[posting.noteId] += posting.termFrequency;
        }
    }

    std::vector<Posting> result;
    result.reserve(merged.size());
    for (const auto& entry : merged) {
        result.push_back(Posting{entry.first, entry.second});
    }
    return result;
}

int InvertedIndex::documentLength(NoteId id) const {
    const auto it = docLengths_.find(id);
    return it == docLengths_.end() ? 0 : it->second;
}

} // namespace inkwell
