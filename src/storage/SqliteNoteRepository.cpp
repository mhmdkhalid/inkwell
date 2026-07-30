#include "storage/SqliteNoteRepository.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <atomic>

namespace inkwell {
namespace {

// Qt identifies connections by name globally. Each repository therefore needs
// its own, or two instances would silently share one database -- which the
// tests, each wanting a private ":memory:" database, would expose immediately.
QString makeConnectionName() {
    static std::atomic<int> counter{0};
    return QStringLiteral("inkwell_%1").arg(counter.fetch_add(1));
}

Note noteFromQuery(const QSqlQuery& query) {
    Note note;
    note.id = query.value(0).toLongLong();
    note.title = query.value(1).toString().toStdString();
    note.body = query.value(2).toString().toStdString();
    note.updatedAt = query.value(3).toLongLong();
    return note;
}

} // namespace

SqliteNoteRepository::SqliteNoteRepository(const QString& databasePath)
    : connectionName_(makeConnectionName()) {
    QSqlDatabase database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName_);
    database.setDatabaseName(databasePath);

    if (!database.open()) {
        lastError_ = database.lastError().text().toStdString();
        return;
    }
    createSchema();
}

SqliteNoteRepository::~SqliteNoteRepository() {
    // The QSqlDatabase copy must be destroyed before removeDatabase is called,
    // or Qt warns that the connection is still in use. Hence the inner scope.
    {
        QSqlDatabase database = QSqlDatabase::database(connectionName_, false);
        if (database.isOpen()) {
            database.close();
        }
    }
    QSqlDatabase::removeDatabase(connectionName_);
}

bool SqliteNoteRepository::isOpen() const {
    // `false` means "do not try to open it as a side effect of asking".
    return QSqlDatabase::database(connectionName_, false).isOpen();
}

bool SqliteNoteRepository::createSchema() {
    QSqlQuery query(QSqlDatabase::database(connectionName_));
    const bool ok = query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS notes ("
                                              "  id         INTEGER PRIMARY KEY AUTOINCREMENT,"
                                              "  title      TEXT    NOT NULL,"
                                              "  body       TEXT    NOT NULL,"
                                              "  updated_at INTEGER NOT NULL DEFAULT 0)"));
    if (!ok) {
        lastError_ = query.lastError().text().toStdString();
    }
    return ok;
}

NoteId SqliteNoteRepository::add(const Note& note) {
    QSqlQuery query(QSqlDatabase::database(connectionName_));

    // Prepared statement with bound values, never string concatenation. The
    // values travel to SQLite separately from the SQL text, so a note titled
    // "'); DROP TABLE notes;--" is stored as ordinary text and never executed.
    query.prepare(QStringLiteral(
        "INSERT INTO notes (title, body, updated_at) VALUES (:title, :body, :updated_at)"));
    query.bindValue(QStringLiteral(":title"), QString::fromStdString(note.title));
    query.bindValue(QStringLiteral(":body"), QString::fromStdString(note.body));
    query.bindValue(QStringLiteral(":updated_at"), static_cast<qint64>(note.updatedAt));

    if (!query.exec()) {
        lastError_ = query.lastError().text().toStdString();
        return 0;
    }
    return query.lastInsertId().toLongLong();
}

bool SqliteNoteRepository::update(const Note& note) {
    QSqlQuery query(QSqlDatabase::database(connectionName_));
    query.prepare(QStringLiteral("UPDATE notes SET title = :title, body = :body, "
                                 "updated_at = :updated_at WHERE id = :id"));
    query.bindValue(QStringLiteral(":title"), QString::fromStdString(note.title));
    query.bindValue(QStringLiteral(":body"), QString::fromStdString(note.body));
    query.bindValue(QStringLiteral(":updated_at"), static_cast<qint64>(note.updatedAt));
    query.bindValue(QStringLiteral(":id"), static_cast<qint64>(note.id));

    if (!query.exec()) {
        lastError_ = query.lastError().text().toStdString();
        return false;
    }
    // A syntactically fine UPDATE that matched no rows is still a failure from
    // the caller's point of view -- the note it asked to change does not exist.
    return query.numRowsAffected() > 0;
}

bool SqliteNoteRepository::remove(NoteId id) {
    QSqlQuery query(QSqlDatabase::database(connectionName_));
    query.prepare(QStringLiteral("DELETE FROM notes WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), static_cast<qint64>(id));

    if (!query.exec()) {
        lastError_ = query.lastError().text().toStdString();
        return false;
    }
    return query.numRowsAffected() > 0;
}

std::vector<Note> SqliteNoteRepository::loadAll() const {
    std::vector<Note> notes;

    QSqlQuery query(QSqlDatabase::database(connectionName_));
    if (!query.exec(QStringLiteral("SELECT id, title, body, updated_at FROM notes "
                                   "ORDER BY updated_at DESC, id DESC"))) {
        lastError_ = query.lastError().text().toStdString();
        return notes;
    }

    while (query.next()) {
        notes.push_back(noteFromQuery(query));
    }
    return notes;
}

std::optional<Note> SqliteNoteRepository::findById(NoteId id) const {
    QSqlQuery query(QSqlDatabase::database(connectionName_));
    query.prepare(
        QStringLiteral("SELECT id, title, body, updated_at FROM notes WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), static_cast<qint64>(id));

    if (!query.exec() || !query.next()) {
        return std::nullopt;
    }
    return noteFromQuery(query);
}

} // namespace inkwell
