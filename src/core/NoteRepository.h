#pragma once

#include "core/Note.h"

#include <optional>
#include <vector>

namespace inkwell {

// What the application needs from durable storage -- and nothing more.
//
// This interface lives in core/ and mentions no database, no Qt and no SQL. The
// SQLite implementation lives in storage/ and depends on *this*, not the other
// way round. That inversion is what lets the tests run the whole application
// against a fake in-memory repository, with no database anywhere in sight.
class NoteRepository {
public:
    virtual ~NoteRepository() = default;

    // Returns the id assigned to the stored note, or 0 on failure.
    virtual NoteId add(const Note& note) = 0;

    virtual bool update(const Note& note) = 0;
    virtual bool remove(NoteId id) = 0;

    virtual std::vector<Note> loadAll() const = 0;
    virtual std::optional<Note> findById(NoteId id) const = 0;
};

} // namespace inkwell
