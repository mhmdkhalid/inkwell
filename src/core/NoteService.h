#pragma once

#include "core/InvertedIndex.h"
#include "core/Note.h"
#include "core/NoteRepository.h"
#include "core/SearchEngine.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace inkwell {

// Coordinates the two halves of the application: durable storage and the
// in-memory search index.
//
// Every change goes through here for one reason -- the database and the index
// must never disagree. If the UI wrote to the database directly, the index would
// silently go stale and search would start returning notes that no longer exist,
// or missing notes that do. Funnelling writes through a single place makes that
// impossible by construction rather than by discipline.
//
// It depends on the NoteRepository interface, never on SQLite.
class NoteService {
public:
    explicit NoteService(NoteRepository& repository);

    // Loads every note from storage and rebuilds the index from scratch.
    void reload();

    NoteId create(const std::string& title, const std::string& body);
    bool update(NoteId id, const std::string& title, const std::string& body);
    bool remove(NoteId id);

    // Most recently edited first.
    std::vector<Note> all() const;
    std::optional<Note> byId(NoteId id) const;

    // Ranked, best match first. An empty query returns everything, so clearing
    // the search box restores the full list rather than emptying it.
    std::vector<Note> search(const std::string& query) const;

    std::size_t count() const { return notes_.size(); }

private:
    static std::string indexableText(const Note& note);
    static std::int64_t now();

    NoteRepository& repository_;

    // The whole corpus is held in memory. For a personal notes app that is a few
    // hundred kilobytes at most, and it means a search result can be turned back
    // into a Note without a database round-trip per hit.
    std::map<NoteId, Note> notes_;

    // Declared before engine_ on purpose: SearchEngine holds a reference to this
    // index, and members are initialised in declaration order.
    InvertedIndex index_;
    SearchEngine engine_;
};

} // namespace inkwell
