#include "core/InvertedIndex.h"

#include <QtTest>

using namespace inkwell;

class TestInvertedIndex : public QObject {
    Q_OBJECT

private slots:
    void findsNoteContainingTerm();
    void returnsNullForUnknownTerm();
    void countsRepeatedOccurrences();
    void reindexingReplacesRatherThanDuplicates();
    void removingNoteDropsItsPostings();
    void removingNoteDropsTermThatBecomesUnused();
    void prefixSearchFindsAllMatchingTerms();
    void prefixSearchStopsAtNonMatchingTerms();
    void tracksDocumentCountAndLength();
};

void TestInvertedIndex::findsNoteContainingTerm() {
    InvertedIndex index;
    index.addNote(1, "the quick brown fox");

    const std::vector<Posting>* postings = index.postingsFor("brown");
    QVERIFY(postings != nullptr);
    QCOMPARE(postings->size(), std::size_t(1));
    QCOMPARE(postings->front().noteId, NoteId(1));
}

void TestInvertedIndex::returnsNullForUnknownTerm() {
    InvertedIndex index;
    index.addNote(1, "hello");
    QVERIFY(index.postingsFor("goodbye") == nullptr);
}

void TestInvertedIndex::countsRepeatedOccurrences() {
    InvertedIndex index;
    index.addNote(1, "test test test");

    const std::vector<Posting>* postings = index.postingsFor("test");
    QVERIFY(postings != nullptr);
    // One posting for the note, with a frequency of three -- not three postings.
    QCOMPARE(postings->size(), std::size_t(1));
    QCOMPARE(postings->front().termFrequency, 3);
}

void TestInvertedIndex::reindexingReplacesRatherThanDuplicates() {
    InvertedIndex index;
    index.addNote(1, "original text");
    index.addNote(1, "replacement text");

    QVERIFY(index.postingsFor("original") == nullptr);

    const std::vector<Posting>* postings = index.postingsFor("text");
    QVERIFY(postings != nullptr);
    QCOMPARE(postings->size(), std::size_t(1));
    QCOMPARE(index.documentCount(), std::size_t(1));
}

void TestInvertedIndex::removingNoteDropsItsPostings() {
    InvertedIndex index;
    index.addNote(1, "shared word");
    index.addNote(2, "shared word");

    index.removeNote(1);

    const std::vector<Posting>* postings = index.postingsFor("shared");
    QVERIFY(postings != nullptr);
    QCOMPARE(postings->size(), std::size_t(1));
    QCOMPARE(postings->front().noteId, NoteId(2));
}

void TestInvertedIndex::removingNoteDropsTermThatBecomesUnused() {
    InvertedIndex index;
    index.addNote(1, "unique");
    QCOMPARE(index.termCount(), std::size_t(1));

    index.removeNote(1);
    // The term must disappear entirely, not linger as an empty posting list.
    QCOMPARE(index.termCount(), std::size_t(0));
    QVERIFY(index.postingsFor("unique") == nullptr);
}

void TestInvertedIndex::prefixSearchFindsAllMatchingTerms() {
    InvertedIndex index;
    index.addNote(1, "index");
    index.addNote(2, "indexing");
    index.addNote(3, "unrelated");

    const std::vector<Posting> postings = index.postingsForPrefix("inde");
    QCOMPARE(postings.size(), std::size_t(2));
    QCOMPARE(postings[0].noteId, NoteId(1));
    QCOMPARE(postings[1].noteId, NoteId(2));
}

void TestInvertedIndex::prefixSearchStopsAtNonMatchingTerms() {
    InvertedIndex index;
    index.addNote(1, "apple banana cherry");

    QVERIFY(index.postingsForPrefix("ban").size() == std::size_t(1));
    QVERIFY(index.postingsForPrefix("zzz").empty());
}

void TestInvertedIndex::tracksDocumentCountAndLength() {
    InvertedIndex index;
    index.addNote(1, "one two three");
    index.addNote(2, "");

    QCOMPARE(index.documentCount(), std::size_t(2));
    QCOMPARE(index.documentLength(1), 3);
    // An empty note still counts as a document, but has zero length.
    QCOMPARE(index.documentLength(2), 0);
}

QTEST_APPLESS_MAIN(TestInvertedIndex)
#include "tst_invertedindex.moc"
