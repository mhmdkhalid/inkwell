#include "ui/NoteListModel.h"

namespace inkwell {

NoteListModel::NoteListModel(QObject* parent) : QAbstractListModel(parent) {}

void NoteListModel::setNotes(const std::vector<Note>& notes) {
    // A full reset is the honest signal here: after a search the list is an
    // entirely different set of notes in a different order, so there is no
    // useful row-by-row correspondence to report. Emitting fine-grained
    // insert/remove/move signals would matter for a very long list; for a
    // personal notes app it would be complexity without benefit.
    beginResetModel();
    notes_ = notes;
    endResetModel();
}

NoteId NoteListModel::noteIdAt(int row) const {
    if (row < 0 || row >= static_cast<int>(notes_.size())) {
        return 0;
    }
    return notes_[static_cast<std::size_t>(row)].id;
}

int NoteListModel::rowForNoteId(NoteId id) const {
    for (std::size_t i = 0; i < notes_.size(); ++i) {
        if (notes_[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int NoteListModel::rowCount(const QModelIndex& parent) const {
    // A flat list has rows only at the top level; a valid parent would mean the
    // view is asking about children of a row, which do not exist here.
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(notes_.size());
}

QVariant NoteListModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(notes_.size())) {
        return QVariant();
    }

    const Note& note = notes_[static_cast<std::size_t>(index.row())];

    switch (role) {
    case Qt::DisplayRole: {
        const QString title = QString::fromStdString(note.title).trimmed();
        return title.isEmpty() ? tr("Untitled") : title;
    }
    case Qt::ToolTipRole: {
        QString preview = QString::fromStdString(note.body).simplified();
        if (preview.size() > 120) {
            preview = preview.left(120) + QStringLiteral("…");
        }
        return preview;
    }
    case NoteIdRole:
        return QVariant::fromValue(static_cast<qint64>(note.id));
    default:
        return QVariant();
    }
}

} // namespace inkwell
