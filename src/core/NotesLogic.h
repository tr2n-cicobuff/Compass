// NotesLogic.h — journal and projects, without windows.
//
// The journal is stored newest first (as in the HTML version) but read like a book:
// the first page is the oldest entry. That's why pages() returns the list reversed.
//
// "Change a field" functions return false if there is nothing to change (no entry or the
// text is the same), so the page leaves data alone and no save is triggered.

#pragma once

#include "Models.h"

#include <QDateTime>
#include <QList>
#include <QString>

namespace compass::NotesLogic {

// ---- journal ----

// A new entry goes to the top of the list. Empty text → nullptr (the title is optional).
JournalEntry *addEntry(Data &data, const QString &title, const QString &text, const QDateTime &now);
bool setEntryTitle(Data &data, const QString &id, const QString &title);
bool setEntryText(Data &data, const QString &id, const QString &text);   // empty text is not saved
bool removeEntry(Data &data, const QString &id);

// Book pages, oldest to newest. query searches title and text case-insensitively.
QList<const JournalEntry *> pages(const Data &data, const QString &query = QString());

// ---- projects ----

Project *addProject(Data &data, const QString &name);   // at the end of the list; empty name → nullptr
bool removeProject(Data &data, const QString &id);
bool setProjectNote(Data &data, const QString &id, const QString &note);

} // namespace compass::NotesLogic
