#pragma once

#include <cstdint>
#include <string>

namespace inkwell {

using NoteId = std::int64_t;

struct Note {
    NoteId id = 0;
    std::string title;
    std::string body;
};

} // namespace inkwell
