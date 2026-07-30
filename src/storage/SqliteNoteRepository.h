#pragma once

#include "core/NoteRepository.h"

#include <QString>

#include <string>

namespace inkwell {

// SQLite-backed NoteRepository, built on Qt SQL.
//
// This is the only class in the project aware that a database exists. core/
// depends on the NoteRepository interface and never on this type, so the search
// logic could be pointed at a different store without a single change to core.
//
// It is also the boundary where QString meets std::string: Qt types stop here,
// and everything handed back to core is plain standard-library C++.
class SqliteNoteRepository : public NoteRepository {
public:
    // Pass ":memory:" for a private, throwaway database -- which is what the
    // tests use, so they need no files and no cleanup.
    explicit SqliteNoteRepository(const QString& databasePath);
    ~SqliteNoteRepository() override;

    // Holds a named database connection, so copying it would mean two objects
    // owning one connection and removing it twice.
    SqliteNoteRepository(const SqliteNoteRepository&) = delete;
    SqliteNoteRepository& operator=(const SqliteNoteRepository&) = delete;

    bool isOpen() const;
    std::string lastError() const { return lastError_; }

    NoteId add(const Note& note) override;
    bool update(const Note& note) override;
    bool remove(NoteId id) override;
    std::vector<Note> loadAll() const override;
    std::optional<Note> findById(NoteId id) const override;

private:
    bool createSchema();

    QString connectionName_;
    mutable std::string lastError_;
};

} // namespace inkwell
