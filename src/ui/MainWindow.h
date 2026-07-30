#pragma once

#include "core/NoteService.h"

#include <QMainWindow>

class QLabel;
class QLineEdit;
class QListView;
class QPlainTextEdit;
class QTimer;
class QItemSelection;

namespace inkwell {

class NoteListModel;

// The application window: search box and note list on the left, editor on the
// right.
//
// It owns no data of its own. Every read and every write goes through
// NoteService, so the window cannot put the database and the search index out of
// step even by accident.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(NoteService& service, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onSearchTextChanged();
    void onSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected);
    void onEditorChanged();
    void onNewNote();
    void onDeleteNote();
    void saveCurrentNote();

private:
    void buildUi();
    void refreshList(NoteId keepSelected);
    void loadNoteIntoEditor(NoteId id);
    void setEditorEnabled(bool enabled);
    void updateStatus(std::size_t shown);

    NoteService& service_;

    NoteListModel* model_ = nullptr;
    QLineEdit* searchBox_ = nullptr;
    QListView* listView_ = nullptr;
    QLineEdit* titleEdit_ = nullptr;
    QPlainTextEdit* bodyEdit_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QTimer* autoSaveTimer_ = nullptr;

    NoteId currentNoteId_ = 0;

    // Set while the editor is being filled programmatically.
    //
    // Without it: loading a note calls setText(), setText() emits textChanged,
    // textChanged schedules an auto-save, and the app saves a note the user
    // never touched -- bumping its timestamp and reordering the list on mere
    // selection. The flag breaks that feedback loop.
    bool loadingIntoEditor_ = false;
};

} // namespace inkwell
