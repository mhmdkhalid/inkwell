#include "core/NoteService.h"

#include "core/Tokenizer.h"

#include <algorithm>
#include <ctime>

namespace inkwell {

NoteService::NoteService(NoteRepository& repository)
    : repository_(repository), engine_(index_) {}

std::string NoteService::indexableText(const Note& note) {
    // Title and body are indexed as one document, so a note is found by its
    // title just as readily as by its contents.
    return note.title + " " + note.body;
}

std::int64_t NoteService::now() {
    return static_cast<std::int64_t>(std::time(nullptr));
}

void NoteService::reload() {
    index_.clear();
    notes_.clear();

    for (const Note& note : repository_.loadAll()) {
        notes_[note.id] = note;
        index_.addNote(note.id, indexableText(note));
    }
}

NoteId NoteService::create(const std::string& title, const std::string& body) {
    Note note;
    note.title = title;
    note.body = body;
    note.updatedAt = now();

    const NoteId id = repository_.add(note);
    if (id == 0) {
        // Storage refused the insert, so the index must not be touched -- adding
        // it anyway is exactly how the two would drift apart.
        return 0;
    }

    note.id = id;
    notes_[id] = note;
    index_.addNote(id, indexableText(note));
    return id;
}

bool NoteService::update(NoteId id, const std::string& title, const std::string& body) {
    const auto it = notes_.find(id);
    if (it == notes_.end()) {
        return false;
    }

    Note updated = it->second;
    updated.title = title;
    updated.body = body;
    updated.updatedAt = now();

    if (!repository_.update(updated)) {
        return false;
    }

    it->second = updated;
    // addNote drops the note's previous postings first, so editing a note never
    // leaves its old words searchable.
    index_.addNote(id, indexableText(updated));
    return true;
}

bool NoteService::remove(NoteId id) {
    if (notes_.find(id) == notes_.end()) {
        return false;
    }
    if (!repository_.remove(id)) {
        return false;
    }

    notes_.erase(id);
    index_.removeNote(id);
    return true;
}

std::vector<Note> NoteService::all() const {
    std::vector<Note> result;
    result.reserve(notes_.size());
    for (const auto& entry : notes_) {
        result.push_back(entry.second);
    }

    std::sort(result.begin(), result.end(), [](const Note& a, const Note& b) {
        if (a.updatedAt != b.updatedAt) {
            return a.updatedAt > b.updatedAt;
        }
        // Two notes saved in the same second would otherwise order arbitrarily.
        return a.id > b.id;
    });
    return result;
}

std::optional<Note> NoteService::byId(NoteId id) const {
    const auto it = notes_.find(id);
    if (it == notes_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<Note> NoteService::search(const std::string& query) const {
    const std::vector<SearchResult> ranked = engine_.search(query);

    if (ranked.empty()) {
        // An empty result means one of two different things. If the query held
        // no searchable words at all, the user has simply cleared the box and
        // wants the full list back. If it held words that matched nothing, the
        // honest answer is no results.
        return Tokenizer::tokenize(query).empty() ? all() : std::vector<Note>{};
    }

    std::vector<Note> result;
    result.reserve(ranked.size());
    for (const SearchResult& hit : ranked) {
        const auto it = notes_.find(hit.noteId);
        if (it != notes_.end()) {
            result.push_back(it->second);
        }
    }
    return result;
}

} // namespace inkwell
