#include "core/Tokenizer.h"

#include <QtTest>

using namespace inkwell;

namespace {

// Converted to QStringList purely so QCOMPARE prints a readable diff on failure.
QStringList tokens(const std::string& text) {
    QStringList out;
    for (const std::string& token : Tokenizer::tokenize(text)) {
        out << QString::fromStdString(token);
    }
    return out;
}

} // namespace

class TestTokenizer : public QObject {
    Q_OBJECT

private slots:
    void lowercasesAsciiLetters();
    void splitsOnWhitespaceAndPunctuation();
    void ignoresLeadingAndTrailingSeparators();
    void keepsDigitsAsTerms();
    void keepsUtf8WordsIntact();
    void returnsNothingForEmptyOrSeparatorOnlyInput();
};

void TestTokenizer::lowercasesAsciiLetters() {
    QCOMPARE(tokens("Hello WORLD"), QStringList({"hello", "world"}));
}

void TestTokenizer::splitsOnWhitespaceAndPunctuation() {
    QCOMPARE(tokens("search-engine, indexed!"), QStringList({"search", "engine", "indexed"}));
}

void TestTokenizer::ignoresLeadingAndTrailingSeparators() {
    // The trailing word matters: the loop only flushes on a separator, so a word
    // at the very end is the easy case to get wrong.
    QCOMPARE(tokens("   padded   "), QStringList({"padded"}));
}

void TestTokenizer::keepsDigitsAsTerms() {
    QCOMPARE(tokens("Qt 6 released"), QStringList({"qt", "6", "released"}));
}

void TestTokenizer::keepsUtf8WordsIntact() {
    // "über" must survive as one term rather than splitting around the 2-byte ü.
    QCOMPARE(tokens("über").size(), 1);
    QCOMPARE(tokens("Prüfung morgen").size(), 2);
}

void TestTokenizer::returnsNothingForEmptyOrSeparatorOnlyInput() {
    QVERIFY(Tokenizer::tokenize("").empty());
    QVERIFY(Tokenizer::tokenize("   ...  ").empty());
}

QTEST_APPLESS_MAIN(TestTokenizer)
#include "tst_tokenizer.moc"
