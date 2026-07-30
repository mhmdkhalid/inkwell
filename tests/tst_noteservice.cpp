#include "core/NoteService.h"

#include <QtTest>

#include <map>

using namespace inkwell;

namespace {

// A complete NoteRepository with no database behind it -- just a map.
//
// This is the payoff of NoteService depending on the interface rather than on
// SqliteNoteRepository: the entire service can be exercised here with no SQL
// driver, no file on disk and nothing to clean up afterwards. It also lets a
// test simulate a storage failure on demand, which is awkward to provoke from a
// real database.
class FakeNoteRepository : public NoteRepository {
public:
    bool failNextWrite = false;

    NoteId add(const Note& note) override {
        if (failNextWrite) {
            failNextWrite = false;
            return 0;
        }
        Note stored = note;
        stored.id = nextId_++;
        notes_[stored.id] = stored;
        return stored.id;
    }

    bool update(const Note& note) override {
        if (failNextWrite) {
            failNextWrite = false;
            return false;
        }
        if (notes_.find(note.id) == notes_.end()) return false;
        notes_[note.id] = note;
        return true;
    }

    bool remove(NoteId id) override { return notes_.erase(id) > 0; }

    std::vector<Note> loadAll() const override {
        std::vector<Note> all;
        for (const auto& entry : notes_) all.push_back(entry.second);
        return all;
    }

    std::optional<Note> findById(NoteId id) const override {
        const auto it = notes_.find(id);
        if (it == notes_.end()) return std::nullopt;
        return it->second;
    }

private:
    std::map<NoteId, Note> notes_;
    NoteId nextId_ = 1;
};

} // namespace

class TestNoteService : public QObject {
    Q_OBJECT

private slots:
    void createStoresAndIndexesNote();
    void searchFindsNoteByTitle();
    void updateMakesOldWordsUnsearchable();
    void removeTakesNoteOutOfSearch();
    void emptyQueryReturnsEverything();
    void unmatchedQueryReturnsNothing();
    void reloadRebuildsIndexFromStorage();
    void failedStorageWriteLeavesIndexUntouched();
    void updatingUnknownNoteFails();
};

void TestNoteService::createStoresAndIndexesNote() {
    FakeNoteRepository repository;
    NoteService service(repository);

    const NoteId id = service.create("Groceries", "milk and bread");

    QVERIFY(id != 0);
    QCOMPARE(service.count(), std::size_t(1));
    QVERIFY(service.byId(id).has_value());
    QCOMPARE(service.search("milk").size(), std::size_t(1));
}

void TestNoteService::searchFindsNoteByTitle() {
    FakeNoteRepository repository;
    NoteService service(repository);
    service.create("Kubernetes", "unrelated body text");

    // Title and body are indexed together, so the title is searchable too.
    const std::vector<Note> results = service.search("kubernetes");
    QCOMPARE(results.size(), std::size_t(1));
    QCOMPARE(results.front().title, std::string("Kubernetes"));
}

void TestNoteService::updateMakesOldWordsUnsearchable() {
    FakeNoteRepository repository;
    NoteService service(repository);
    const NoteId id = service.create("Note", "aardvark");

    QCOMPARE(service.search("aardvark").size(), std::size_t(1));

    QVERIFY(service.update(id, "Note", "bumblebee"));

    // The stale word must be gone from the index, not merely outranked.
    QVERIFY(service.search("aardvark").empty());
    QCOMPARE(service.search("bumblebee").size(), std::size_t(1));
}

void TestNoteService::removeTakesNoteOutOfSearch() {
    FakeNoteRepository repository;
    NoteService service(repository);
    const NoteId id = service.create("Doomed", "ephemeral content");

    QVERIFY(service.remove(id));
    QCOMPARE(service.count(), std::size_t(0));
    QVERIFY(service.search("ephemeral").empty());
    QVERIFY(!service.byId(id).has_value());
}

void TestNoteService::emptyQueryReturnsEverything() {
    FakeNoteRepository repository;
    NoteService service(repository);
    service.create("First", "alpha");
    service.create("Second", "beta");

    // Clearing the search box should restore the list, not empty it.
    QCOMPARE(service.search("").size(), std::size_t(2));
    QCOMPARE(service.search("   ...  ").size(), std::size_t(2));
}

void TestNoteService::unmatchedQueryReturnsNothing() {
    FakeNoteRepository repository;
    NoteService service(repository);
    service.create("First", "alpha");

    // A real word that matches nothing is different from an empty query.
    QVERIFY(service.search("zebra").empty());
}

void TestNoteService::reloadRebuildsIndexFromStorage() {
    FakeNoteRepository repository;

    {
        NoteService seeding(repository);
        seeding.create("Persisted", "durable content");
    }

    // A fresh service over the same storage: nothing is indexed until reload().
    NoteService restored(repository);
    QCOMPARE(restored.count(), std::size_t(0));

    restored.reload();
    QCOMPARE(restored.count(), std::size_t(1));
    QCOMPARE(restored.search("durable").size(), std::size_t(1));
}

void TestNoteService::failedStorageWriteLeavesIndexUntouched() {
    FakeNoteRepository repository;
    NoteService service(repository);

    repository.failNextWrite = true;
    const NoteId id = service.create("Rejected", "should not be searchable");

    // The whole point of routing writes through the service: a refused insert
    // must not leave a phantom entry in the index.
    QCOMPARE(id, NoteId(0));
    QCOMPARE(service.count(), std::size_t(0));
    QVERIFY(service.search("searchable").empty());
}

void TestNoteService::updatingUnknownNoteFails() {
    FakeNoteRepository repository;
    NoteService service(repository);

    QVERIFY(!service.update(999, "ghost", "ghost"));
    QVERIFY(!service.remove(999));
}

QTEST_APPLESS_MAIN(TestNoteService)
#include "tst_noteservice.moc"
