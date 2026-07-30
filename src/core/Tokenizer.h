#pragma once

#include <string>
#include <vector>

namespace inkwell {

// Splits raw text into normalised search terms.
//
// Rules:
//   - any run of non-word characters acts as a separator
//   - ASCII letters are lower-cased so that "Hello" and "hello" are one term
//
// The same tokenizer is used both when indexing a note and when parsing a
// query. That is deliberate: if the two ever disagreed, a word could be stored
// under one term and searched for under another, and nothing would ever match.
class Tokenizer {
public:
    static std::vector<std::string> tokenize(const std::string& text);

private:
    static bool isWordChar(unsigned char c);
    static char toLowerAscii(unsigned char c);
};

} // namespace inkwell
