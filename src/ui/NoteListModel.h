#pragma once

#include "core/Note.h"

#include <QAbstractListModel>

#include <vector>

namespace inkwell {

// Adapts a plain std::vector<Note> to Qt's model/view framework.
//
// The view never holds the data; it asks the model for whatever it currently
// needs to paint. When the model announces a change, every attached view redraws
// itself -- which is the Observer pattern wearing Qt's naming.
//
// This class is the reason core/ can stay Qt-free: the translation from plain
// C++ types into what a QListView wants happens here, at the edge.
class NoteListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        NoteIdRole = Qt::UserRole + 1
    };

    explicit NoteListModel(QObject* parent = nullptr);

    void setNotes(const std::vector<Note>& notes);

    NoteId noteIdAt(int row) const;
    int rowForNoteId(NoteId id) const;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;

private:
    std::vector<Note> notes_;
};

} // namespace inkwell
