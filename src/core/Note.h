#pragma once

#include <cstdint>
#include <string>

namespace inkwell {

using NoteId = std::int64_t;

struct Note {
    NoteId id = 0;
    std::string title;
    std::string body;

    // Unix seconds. Used to order the note list by most recently edited.
    std::int64_t updatedAt = 0;
};

} // namespace inkwell
