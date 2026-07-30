#include "core/InvertedIndex.h"
#include "core/SearchEngine.h"

#include <QtTest>

using namespace inkwell;

class TestSearchEngine : public QObject {
    Q_OBJECT

private slots:
    void findsNoteContainingQueryTerm();
    void returnsNothingForEmptyQueryOrIndex();
    void requiresEveryTermToMatch();
    void treatsFinalTermAsPrefix();
    void rarerTermOutranksCommonTerm();
    void shorterNoteOutranksLongerNoteWithSameHitCount();
    void resultsAreSortedByDescendingScore();
};

void TestSearchEngine::findsNoteContainingQueryTerm() {
    InvertedIndex index;
    index.addNote(1, "meeting notes about the budget");
    index.addNote(2, "shopping list");

    const SearchEngine engine(index);
    const std::vector<SearchResult> results = engine.search("budget");

    QCOMPARE(results.size(), std::size_t(1));
    QCOMPARE(results.front().noteId, NoteId(1));
}

void TestSearchEngine::returnsNothingForEmptyQueryOrIndex() {
    InvertedIndex index;
    const SearchEngine emptyEngine(index);
    QVERIFY(emptyEngine.search("anything").empty());

    index.addNote(1, "content");
    const SearchEngine engine(index);
    QVERIFY(engine.search("").empty());
    QVERIFY(engine.search("   ").empty());
}

void TestSearchEngine::requiresEveryTermToMatch() {
    InvertedIndex index;
    index.addNote(1, "alpha beta");
    index.addNote(2, "alpha gamma");

    const SearchEngine engine(index);

    // Only note 1 has both terms. "beta" is complete here because it is followed
    // by another term, so it is matched exactly.
    QCOMPARE(engine.search("beta alpha").size(), std::size_t(1));
    QCOMPARE(engine.search("beta alpha").front().noteId, NoteId(1));

    // No note contains "delta", so the whole query fails.
    QVERIFY(engine.search("alpha delta").empty());
}

void TestSearchEngine::treatsFinalTermAsPrefix() {
    InvertedIndex index;
    index.addNote(1, "inverted index");

    const SearchEngine engine(index);
    // Still mid-word: "inde" must already find "index".
    QCOMPARE(engine.search("inde").size(), std::size_t(1));
    QCOMPARE(engine.search("inv").size(), std::size_t(1));
}

void TestSearchEngine::rarerTermOutranksCommonTerm() {
    InvertedIndex index;
    // Every note is the same length and each queried term occurs exactly once,
    // so term frequency is identical across the comparison. That leaves IDF as
    // the only thing that can separate the scores -- which is the point of the
    // test. Varying note length here would measure TF and IDF at once and prove
    // neither.
    index.addNote(1, "alpha common");
    index.addNote(2, "beta common");
    index.addNote(3, "rare common");

    const SearchEngine engine(index);

    const std::vector<SearchResult> rare = engine.search("rare");
    const std::vector<SearchResult> common = engine.search("common");

    QCOMPARE(rare.size(), std::size_t(1));
    QCOMPARE(common.size(), std::size_t(3));

    // "common" is in every note and so narrows nothing down; "rare" is in one
    // and points straight at it.
    QVERIFY(rare.front().score > common.front().score);
}

void TestSearchEngine::shorterNoteOutranksLongerNoteWithSameHitCount() {
    InvertedIndex index;
    index.addNote(1, "target");
    index.addNote(2, "target padding padding padding padding padding");

    const SearchEngine engine(index);
    const std::vector<SearchResult> results = engine.search("target");

    QCOMPARE(results.size(), std::size_t(2));
    // Both mention the term once, but in note 1 it is the entire content.
    QCOMPARE(results.front().noteId, NoteId(1));
    QVERIFY(results[0].score > results[1].score);
}

void TestSearchEngine::resultsAreSortedByDescendingScore() {
    InvertedIndex index;
    index.addNote(1, "qt qt qt");
    index.addNote(2, "qt filler filler filler filler");
    index.addNote(3, "qt filler");

    const SearchEngine engine(index);
    const std::vector<SearchResult> results = engine.search("qt");

    QCOMPARE(results.size(), std::size_t(3));
    for (std::size_t i = 1; i < results.size(); ++i) {
        QVERIFY(results[i - 1].score >= results[i].score);
    }
}

QTEST_APPLESS_MAIN(TestSearchEngine)
#include "tst_searchengine.moc"
