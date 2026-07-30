#include "core/Tokenizer.h"

namespace inkwell {

bool Tokenizer::isWordChar(unsigned char c) {
    if (c >= '0' && c <= '9') return true;
    if (c >= 'a' && c <= 'z') return true;
    if (c >= 'A' && c <= 'Z') return true;

    // Any byte >= 0x80 belongs to a multi-byte UTF-8 sequence -- the "ü" in
    // "über" is stored as the two bytes 0xC3 0xBC. Treating those bytes as word
    // characters keeps such words in one piece; otherwise "über" would be split
    // into "ber" and the word would be unfindable.
    //
    // Known limitation: these bytes are passed through unchanged, so non-ASCII
    // text is not case-folded. "Über" and "über" are therefore two distinct
    // terms. Correct Unicode case folding needs a real Unicode table (ICU).
    return c >= 0x80;
}

char Tokenizer::toLowerAscii(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return static_cast<char>(c - 'A' + 'a');
    return static_cast<char>(c);
}

std::vector<std::string> Tokenizer::tokenize(const std::string& text) {
    std::vector<std::string> tokens;
    std::string current;

    for (unsigned char c : text) {
        if (isWordChar(c)) {
            current.push_back(toLowerAscii(c));
        } else if (!current.empty()) {
            tokens.push_back(current);
            current.clear();
        }
    }

    // The loop only flushes on a separator, so a trailing word is still pending.
    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

} // namespace inkwell
