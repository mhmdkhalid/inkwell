#include "ui/MainWindow.h"

#include "ui/NoteListModel.h"

#include <QCloseEvent>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

namespace inkwell {
namespace {

// How long the user must stop typing before an edit is written to disk. Long
// enough not to write on every keystroke, short enough that no realistic amount
// of work is at risk.
constexpr int kAutoSaveDelayMs = 800;

} // namespace

MainWindow::MainWindow(NoteService& service, QWidget* parent)
    : QMainWindow(parent), service_(service) {
    buildUi();
    refreshList(0);
    setEditorEnabled(false);
}

void MainWindow::buildUi() {
    setWindowTitle(tr("Inkwell"));
    resize(1000, 640);

    // ---- left: search box above the note list -----------------------------
    searchBox_ = new QLineEdit(this);
    searchBox_->setObjectName(QStringLiteral("searchBox"));
    searchBox_->setPlaceholderText(tr("Search notes…"));
    searchBox_->setClearButtonEnabled(true);

    model_ = new NoteListModel(this);

    listView_ = new QListView(this);
    listView_->setObjectName(QStringLiteral("noteList"));
    listView_->setModel(model_);
    listView_->setSelectionMode(QAbstractItemView::SingleSelection);
    listView_->setUniformItemSizes(true);
    listView_->setSpacing(2);

    auto* leftPanel = new QWidget(this);
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(8, 8, 4, 8);
    leftLayout->setSpacing(6);
    leftLayout->addWidget(searchBox_);
    leftLayout->addWidget(listView_);

    // ---- right: title and body editors -------------------------------------
    titleEdit_ = new QLineEdit(this);
    titleEdit_->setObjectName(QStringLiteral("titleEdit"));
    titleEdit_->setPlaceholderText(tr("Title"));
    QFont titleFont = titleEdit_->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() + 3.0);
    titleFont.setBold(true);
    titleEdit_->setFont(titleFont);

    bodyEdit_ = new QPlainTextEdit(this);
    bodyEdit_->setObjectName(QStringLiteral("bodyEdit"));
    bodyEdit_->setPlaceholderText(tr("Start writing…"));

    auto* rightPanel = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(4, 8, 8, 8);
    rightLayout->setSpacing(6);
    rightLayout->addWidget(titleEdit_);
    rightLayout->addWidget(bodyEdit_);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    setCentralWidget(splitter);

    // ---- toolbar -----------------------------------------------------------
    auto* toolBar = addToolBar(tr("Main"));
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    QAction* newAction = toolBar->addAction(tr("New note"));
    newAction->setShortcut(QKeySequence::New);
    QAction* deleteAction = toolBar->addAction(tr("Delete"));
    deleteAction->setShortcut(QKeySequence::Delete);

    statusLabel_ = new QLabel(this);
    statusBar()->addPermanentWidget(statusLabel_);

    // ---- auto-save timer ---------------------------------------------------
    autoSaveTimer_ = new QTimer(this);
    autoSaveTimer_->setSingleShot(true);
    autoSaveTimer_->setInterval(kAutoSaveDelayMs);

    // ---- wiring ------------------------------------------------------------
    // Search runs on every keystroke with no debounce. That is deliberate: the
    // inverted index answers a query in microseconds against an in-memory map,
    // so there is nothing to throttle. Scanning every note instead would have
    // forced a delay here.
    connect(searchBox_, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);

    connect(listView_->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            &MainWindow::onSelectionChanged);

    connect(titleEdit_, &QLineEdit::textChanged, this, &MainWindow::onEditorChanged);
    connect(bodyEdit_, &QPlainTextEdit::textChanged, this, &MainWindow::onEditorChanged);
    connect(autoSaveTimer_, &QTimer::timeout, this, &MainWindow::saveCurrentNote);

    connect(newAction, &QAction::triggered, this, &MainWindow::onNewNote);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteNote);
}

void MainWindow::refreshList(NoteId keepSelected) {
    const std::vector<Note> notes = service_.search(searchBox_->text().toStdString());
    model_->setNotes(notes);
    updateStatus(notes.size());

    if (keepSelected != 0) {
        const int row = model_->rowForNoteId(keepSelected);
        if (row >= 0) {
            // Re-selecting the same note is harmless: onSelectionChanged returns
            // early when the id has not actually changed, so the editor is not
            // reloaded out from under the user mid-typing.
            listView_->setCurrentIndex(model_->index(row, 0));
            return;
        }
    }

    // Either there is nothing to show at all, or the note being edited has been
    // filtered out by the current search. Both end the same way: clear the
    // editor. Leaving it populated would let the user type into a note the list
    // no longer shows -- editing something invisible, with no selection to
    // explain where the text was going.
    listView_->clearSelection();
    currentNoteId_ = 0;
    loadNoteIntoEditor(0);
    setEditorEnabled(false);
}

void MainWindow::updateStatus(std::size_t shown) {
    const std::size_t total = service_.count();
    if (searchBox_->text().trimmed().isEmpty()) {
        statusLabel_->setText(tr("%1 note(s)").arg(total));
    } else {
        statusLabel_->setText(tr("%1 of %2 note(s)").arg(shown).arg(total));
    }
}

void MainWindow::onSearchTextChanged() {
    // Save before the list is rebuilt, or an edit in progress would be lost when
    // the current note drops out of the filtered results.
    saveCurrentNote();
    refreshList(currentNoteId_);
}

void MainWindow::onSelectionChanged(const QItemSelection& selected, const QItemSelection&) {
    if (selected.indexes().isEmpty()) {
        return;
    }

    const NoteId newId = model_->noteIdAt(selected.indexes().first().row());
    if (newId == currentNoteId_) {
        return; // programmatic re-selection of the same note
    }

    saveCurrentNote(); // flush the note being navigated away from
    currentNoteId_ = newId;
    loadNoteIntoEditor(newId);
    setEditorEnabled(newId != 0);
}

void MainWindow::onEditorChanged() {
    if (loadingIntoEditor_ || currentNoteId_ == 0) {
        return;
    }
    // Restarts on every keystroke, so the save happens once the user pauses
    // rather than once per character.
    autoSaveTimer_->start();
}

void MainWindow::loadNoteIntoEditor(NoteId id) {
    loadingIntoEditor_ = true;

    const std::optional<Note> note = id == 0 ? std::nullopt : service_.byId(id);
    if (note.has_value()) {
        titleEdit_->setText(QString::fromStdString(note->title));
        bodyEdit_->setPlainText(QString::fromStdString(note->body));
    } else {
        titleEdit_->clear();
        bodyEdit_->clear();
    }

    loadingIntoEditor_ = false;
}

void MainWindow::setEditorEnabled(bool enabled) {
    titleEdit_->setEnabled(enabled);
    bodyEdit_->setEnabled(enabled);
}

void MainWindow::saveCurrentNote() {
    autoSaveTimer_->stop();

    if (currentNoteId_ == 0) {
        return;
    }

    const std::optional<Note> stored = service_.byId(currentNoteId_);
    if (!stored.has_value()) {
        return;
    }

    const std::string title = titleEdit_->text().toStdString();
    const std::string body = bodyEdit_->toPlainText().toStdString();

    // Nothing changed: writing anyway would bump updatedAt and reshuffle the
    // list every time the user merely clicked through their notes.
    if (stored->title == title && stored->body == body) {
        return;
    }

    service_.update(currentNoteId_, title, body);

    // The title may have changed, and the note has moved to the top of the
    // "recently edited" order, so the list needs rebuilding around it.
    refreshList(currentNoteId_);
}

void MainWindow::onNewNote() {
    saveCurrentNote();

    // A new note starts empty, so an empty search box is the only state in which
    // it would actually be visible in the list.
    searchBox_->clear();

    const NoteId id = service_.create("", "");
    if (id == 0) {
        QMessageBox::warning(this, tr("Inkwell"), tr("The note could not be created."));
        return;
    }

    currentNoteId_ = id;
    refreshList(id);
    loadNoteIntoEditor(id);
    setEditorEnabled(true);
    titleEdit_->setFocus();
}

void MainWindow::onDeleteNote() {
    if (currentNoteId_ == 0) {
        return;
    }

    const std::optional<Note> note = service_.byId(currentNoteId_);
    const QString title = note.has_value() && !note->title.empty()
                              ? QString::fromStdString(note->title)
                              : tr("this untitled note");

    const auto answer =
        QMessageBox::question(this, tr("Delete note"),
                              tr("Delete %1? This cannot be undone.").arg(title),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    // Stop the pending auto-save first: it would otherwise fire after deletion
    // and try to update a note that no longer exists.
    autoSaveTimer_->stop();

    service_.remove(currentNoteId_);
    currentNoteId_ = 0;
    loadNoteIntoEditor(0);
    setEditorEnabled(false);
    refreshList(0);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    // The auto-save timer may still be pending when the window closes, so the
    // last edit is flushed explicitly rather than lost.
    saveCurrentNote();
    event->accept();
}

} // namespace inkwell
