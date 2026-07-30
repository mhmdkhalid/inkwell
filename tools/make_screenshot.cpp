// Developer utility, not part of the shipped application.
//
// Renders MainWindow with a fixed set of sample notes and writes PNGs for the
// README. Doing this in code rather than with a screen-capture tool keeps the
// images reproducible: same notes, same window size, same result on any machine.

#include "core/NoteService.h"
#include "storage/SqliteNoteRepository.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QLineEdit>
#include <QListView>

using namespace inkwell;

namespace {

void settle() {
    // Let pending layout and paint events run before grabbing.
    for (int i = 0; i < 5; ++i) {
        QApplication::processEvents();
    }
}

bool grabTo(QWidget& widget, const QString& path) {
    settle();
    QDir().mkpath(QFileInfo(path).absolutePath());
    const bool ok = widget.grab().save(path);
    qInfo("%s -> %s", ok ? "wrote" : "FAILED", qPrintable(path));
    return ok;
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    const QString outputDir = argc > 1 ? QString::fromLocal8Bit(argv[1])
                                       : QStringLiteral("docs");

    // ":memory:" keeps this entirely off disk -- running the tool never touches
    // the user's real notes database.
    SqliteNoteRepository repository(QStringLiteral(":memory:"));
    if (!repository.isOpen()) {
        qCritical("could not open in-memory database: %s", repository.lastError().c_str());
        return 1;
    }

    NoteService service(repository);
    service.create("Praxissemester applications",
                   "FERCHAU, Brunel and ALTEN all sent by Friday.\n"
                   "Deutschlandticket covers the commute to Munchen and Nurnberg,\n"
                   "so the search radius is wider than it looks.");
    service.create("Inverted index",
                   "term -> posting list, instead of scanning every note.\n"
                   "std::map keeps terms sorted, so lower_bound() hands back a\n"
                   "contiguous range for any prefix. That is what makes\n"
                   "search-as-you-type possible without a separate trie.");
    service.create("Prufung Regelungstechnik",
                   "Nachste Woche, 15 Uhr, Raum G-201.\n"
                   "Wiederholen: Zustandsraumdarstellung, PID-Regler, Stabilitat.");
    service.create("Qt model/view",
                   "QAbstractListModel needs rowCount() and data().\n"
                   "The view holds no data - it asks the model what to paint,\n"
                   "and repaints when the model says something changed.");
    service.create("Einkaufen", "Milch, Brot, Kaffee, Apfel");

    MainWindow window(service);
    window.resize(1040, 660);
    window.show();

    // Select the second note so the editor pane has real content in the shot.
    if (auto* list = window.findChild<QListView*>(QStringLiteral("noteList"))) {
        settle();
        if (list->model() != nullptr && list->model()->rowCount() > 1) {
            list->setCurrentIndex(list->model()->index(1, 0));
        }
    }

    bool ok = grabTo(window, outputDir + QStringLiteral("/screenshot-main.png"));

    // Second shot: a partial word in the search box, demonstrating that prefix
    // matching narrows the list before the user has finished typing.
    if (auto* search = window.findChild<QLineEdit*>(QStringLiteral("searchBox"))) {
        search->setText(QStringLiteral("inde"));
        settle();

        // Open the single surviving result, so the shot shows the filtered list
        // and the matching note side by side.
        if (auto* list = window.findChild<QListView*>(QStringLiteral("noteList"))) {
            if (list->model() != nullptr && list->model()->rowCount() > 0) {
                list->setCurrentIndex(list->model()->index(0, 0));
            }
        }
        ok = grabTo(window, outputDir + QStringLiteral("/screenshot-search.png")) && ok;
    }

    return ok ? 0 : 1;
}
