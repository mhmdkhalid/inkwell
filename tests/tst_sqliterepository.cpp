#include "storage/SqliteNoteRepository.h"

#include <QtTest>

using namespace inkwell;

namespace {

Note makeNote(const std::string& title, const std::string& body, std::int64_t updatedAt = 100) {
    Note note;
    note.title = title;
    note.body = body;
    note.updatedAt = updatedAt;
    return note;
}

} // namespace

class TestSqliteRepository : public QObject {
    Q_OBJECT

private slots:
    void opensInMemoryDatabase();
    void addAssignsIncreasingIds();
    void findByIdRoundTripsAllFields();
    void findByIdReturnsNothingForUnknownId();
    void updateChangesStoredValues();
    void updateFailsForUnknownId();
    void removeDeletesRow();
    void removeFailsForUnknownId();
    void loadAllOrdersByMostRecentlyUpdated();
    void storesTextThatLooksLikeSql();
    void storesNonAsciiText();
    void separateInstancesDoNotShareData();
};

void TestSqliteRepository::opensInMemoryDatabase() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    QVERIFY2(repository.isOpen(), repository.lastError().c_str());
    QVERIFY(repository.loadAll().empty());
}

void TestSqliteRepository::addAssignsIncreasingIds() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));

    const NoteId first = repository.add(makeNote("A", "one"));
    const NoteId second = repository.add(makeNote("B", "two"));

    QVERIFY(first != 0);
    QVERIFY(second > first);
}

void TestSqliteRepository::findByIdRoundTripsAllFields() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    const NoteId id = repository.add(makeNote("Title", "Body text", 12345));

    const std::optional<Note> loaded = repository.findById(id);
    QVERIFY(loaded.has_value());
    QCOMPARE(loaded->id, id);
    QCOMPARE(loaded->title, std::string("Title"));
    QCOMPARE(loaded->body, std::string("Body text"));
    QCOMPARE(loaded->updatedAt, std::int64_t(12345));
}

void TestSqliteRepository::findByIdReturnsNothingForUnknownId() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    QVERIFY(!repository.findById(999).has_value());
}

void TestSqliteRepository::updateChangesStoredValues() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    const NoteId id = repository.add(makeNote("Before", "old body", 1));

    Note edited = makeNote("After", "new body", 2);
    edited.id = id;
    QVERIFY(repository.update(edited));

    const std::optional<Note> loaded = repository.findById(id);
    QVERIFY(loaded.has_value());
    QCOMPARE(loaded->title, std::string("After"));
    QCOMPARE(loaded->body, std::string("new body"));
    QCOMPARE(loaded->updatedAt, std::int64_t(2));
}

void TestSqliteRepository::updateFailsForUnknownId() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    Note ghost = makeNote("ghost", "ghost");
    ghost.id = 999;
    // Valid SQL that matches no rows is still a failure for the caller.
    QVERIFY(!repository.update(ghost));
}

void TestSqliteRepository::removeDeletesRow() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    const NoteId id = repository.add(makeNote("Doomed", "content"));

    QVERIFY(repository.remove(id));
    QVERIFY(!repository.findById(id).has_value());
    QVERIFY(repository.loadAll().empty());
}

void TestSqliteRepository::removeFailsForUnknownId() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    QVERIFY(!repository.remove(999));
}

void TestSqliteRepository::loadAllOrdersByMostRecentlyUpdated() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    repository.add(makeNote("Oldest", "x", 10));
    repository.add(makeNote("Newest", "y", 30));
    repository.add(makeNote("Middle", "z", 20));

    const std::vector<Note> notes = repository.loadAll();
    QCOMPARE(notes.size(), std::size_t(3));
    QCOMPARE(notes[0].title, std::string("Newest"));
    QCOMPARE(notes[1].title, std::string("Middle"));
    QCOMPARE(notes[2].title, std::string("Oldest"));
}

void TestSqliteRepository::storesTextThatLooksLikeSql() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));

    // If values were concatenated into the SQL instead of bound, this would
    // drop the table. Bound parameters mean it is only ever text.
    const std::string hostile = "'); DROP TABLE notes;--";
    const NoteId id = repository.add(makeNote(hostile, "still here"));

    const std::optional<Note> loaded = repository.findById(id);
    QVERIFY(loaded.has_value());
    QCOMPARE(loaded->title, hostile);
    QCOMPARE(repository.loadAll().size(), std::size_t(1));
}

void TestSqliteRepository::storesNonAsciiText() {
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    const NoteId id = repository.add(makeNote("Prüfung", "Nächste Woche, 15 Uhr"));

    const std::optional<Note> loaded = repository.findById(id);
    QVERIFY(loaded.has_value());
    QCOMPARE(loaded->title, std::string("Prüfung"));
    QCOMPARE(loaded->body, std::string("Nächste Woche, 15 Uhr"));
}

void TestSqliteRepository::separateInstancesDoNotShareData() {
    SqliteNoteRepository first(QStringLiteral(":memory:"));
    SqliteNoteRepository second(QStringLiteral(":memory:"));

    first.add(makeNote("Only in first", "content"));

    // Each instance takes its own named connection, so two in-memory databases
    // stay genuinely independent.
    QCOMPARE(first.loadAll().size(), std::size_t(1));
    QVERIFY(second.loadAll().empty());
}

QTEST_GUILESS_MAIN(TestSqliteRepository)
#include "tst_sqliterepository.moc"
