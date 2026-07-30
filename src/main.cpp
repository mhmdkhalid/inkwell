#include "core/NoteService.h"
#include "storage/SqliteNoteRepository.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

using namespace inkwell;

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Inkwell"));
    QCoreApplication::setApplicationName(QStringLiteral("Inkwell"));

    // Notes belong in the platform's own application-data directory, not next to
    // the executable -- that location is often read-only once an app is
    // installed, and would put user data inside the build folder during
    // development.
    const QString dataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDirectory);
    const QString databasePath = dataDirectory + QStringLiteral("/inkwell.db");

    SqliteNoteRepository repository(databasePath);
    if (!repository.isOpen()) {
        QMessageBox::critical(nullptr, QStringLiteral("Inkwell"),
                              QStringLiteral("Could not open the notes database at:\n%1\n\n%2")
                                  .arg(databasePath)
                                  .arg(QString::fromStdString(repository.lastError())));
        return 1;
    }

    // Wiring happens once, here. main() is the only place that decides a
    // SqliteNoteRepository is the implementation in use; everything downstream
    // sees only the NoteRepository interface.
    NoteService service(repository);
    service.reload();

    MainWindow window(service);
    window.show();

    return app.exec();
}
