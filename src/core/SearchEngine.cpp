#include "core/SearchEngine.h"

#include "core/Tokenizer.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace inkwell {

SearchEngine::SearchEngine(const InvertedIndex& index) : index_(index) {}

std::vector<SearchResult> SearchEngine::search(const std::string& query) const {
    // The query goes through the same tokenizer as the notes, so query terms and
    // indexed terms are normalised identically.
    const std::vector<std::string> terms = Tokenizer::tokenize(query);
    if (terms.empty()) {
        return {};
    }

    const double totalDocs = static_cast<double>(index_.documentCount());
    if (totalDocs == 0.0) {
        return {};
    }

    std::map<NoteId, double> scores;
    bool isFirstTerm = true;

    for (std::size_t i = 0; i < terms.size(); ++i) {
        const bool isLastTerm = (i + 1 == terms.size());

        // Only the last term is treated as a prefix. Earlier terms are complete
        // words -- the user finished typing them and moved on.
        std::vector<Posting> postings;
        if (isLastTerm) {
            postings = index_.postingsForPrefix(terms[i]);
        } else if (const std::vector<Posting>* exact = index_.postingsFor(terms[i])) {
            postings = *exact;
        }

        // AND semantics: one unmatched term means no results at all.
        if (postings.empty()) {
            return {};
        }

        // Smoothed IDF. The +1 terms keep this defined when a term appears in
        // every note, and the trailing +1 keeps the weight positive so a very
        // common term still contributes a little rather than cancelling out.
        const double documentFrequency = static_cast<double>(postings.size());
        const double idf = std::log((1.0 + totalDocs) / (1.0 + documentFrequency)) + 1.0;

        std::map<NoteId, double> termScores;
        for (const Posting& posting : postings) {
            const int length = index_.documentLength(posting.noteId);
            const double tf =
                length > 0 ? static_cast<double>(posting.termFrequency) / length : 0.0;
            termScores[posting.noteId] = tf * idf;
        }

        if (isFirstTerm) {
            scores = std::move(termScores);
            isFirstTerm = false;
        } else {
            // Intersect: drop any note that failed to match this term, and add
            // its contribution to the notes that survive.
            for (auto it = scores.begin(); it != scores.end();) {
                const auto match = termScores.find(it->first);
                if (match == termScores.end()) {
                    it = scores.erase(it);
                } else {
                    it->second += match->second;
                    ++it;
                }
            }
        }

        if (scores.empty()) {
            return {};
        }
    }

    std::vector<SearchResult> results;
    results.reserve(scores.size());
    for (const auto& entry : scores) {
        results.push_back(SearchResult{entry.first, entry.second});
    }

    std::sort(results.begin(), results.end(), [](const SearchResult& a, const SearchResult& b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        // Tie-break on id so equal scores come out in a stable, predictable
        // order rather than whatever the sort happens to produce.
        return a.noteId < b.noteId;
    });

    return results;
}

} // namespace inkwell
