// NotesLogic.cpp

#include "NotesLogic.h"

#include <algorithm>

namespace compass::NotesLogic {

namespace {

// Find an item by id in any list whose items have an id field.
template <typename T>
T *findById(QList<T> &list, const QString &id)
{
    for (T &item : list) {
        if (item.id == id)
            return &item;
    }
    return nullptr;
}

template <typename T>
bool removeById(QList<T> &list, const QString &id)
{
    return list.removeIf([&](const T &item) { return item.id == id; }) > 0;
}

// Write the new value only if it differs. true means the field changed.
bool assign(QString &field, const QString &value)
{
    if (field == value)
        return false;
    field = value;
    return true;
}

} // namespace

JournalEntry *addEntry(Data &data, const QString &title, const QString &text, const QDateTime &now)
{
    const QString body = text.trimmed();
    if (body.isEmpty())
        return nullptr;
    JournalEntry e;
    e.id = newId();
    e.title = title.trimmed();
    e.text = body;
    e.createdAt = now;
    data.journal.prepend(std::move(e));
    return &data.journal.first();
}

bool setEntryTitle(Data &data, const QString &id, const QString &title)
{
    JournalEntry *e = findById(data.journal, id);
    return e && assign(e->title, title.trimmed());
}

bool setEntryText(Data &data, const QString &id, const QString &text)
{
    JournalEntry *e = findById(data.journal, id);
    const QString body = text.trimmed();
    return e && !body.isEmpty() && assign(e->text, body);
}

bool removeEntry(Data &data, const QString &id)
{
    return removeById(data.journal, id);
}

QList<const JournalEntry *> pages(const Data &data, const QString &query)
{
    const QString q = query.trimmed();
    QList<const JournalEntry *> out;
    out.reserve(data.journal.size());
    // Walk from the end: data is newest first, the book is oldest first.
    for (auto it = data.journal.crbegin(); it != data.journal.crend(); ++it) {
        if (q.isEmpty() || it->title.contains(q, Qt::CaseInsensitive) || it->text.contains(q, Qt::CaseInsensitive))
            out.append(&*it);
    }
    return out;
}

Project *addProject(Data &data, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return nullptr;
    Project p;
    p.id = newId();
    p.name = trimmed;
    data.projects.append(std::move(p));
    return &data.projects.last();
}

bool removeProject(Data &data, const QString &id)
{
    return removeById(data.projects, id);
}

bool setProjectNote(Data &data, const QString &id, const QString &note)
{
    Project *p = findById(data.projects, id);
    return p && assign(p->note, note.trimmed());
}

} // namespace compass::NotesLogic
