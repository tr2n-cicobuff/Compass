// Phrases.h — mascot phrases.
//
// Phrases live in resources/phrases.json, not in code: they can be extended
// without touching C++. The class only reads the file and picks a fitting phrase.
//
// Randomness is passed in (QRandomGenerator&): the app passes
// a real generator, and tests a fixed seed so results are repeatable.

#pragma once

#include <QHash>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QString>
#include <QStringList>

namespace compass {

class Phrases
{
public:
    static Phrases fromJson(const QJsonObject &json);
    static Phrases load(const QString &path);   // if the file can't be read, phrases are empty (pick returns "hi!")

    // empty or unknown mood gives a regular phrase (idle + the animal's own).
    // The owl sometimes (12%) shares a fact instead.
    QString pick(const QString &mood, const QString &mascot, QRandomGenerator &rng) const;

    // First phrase after startup.
    QString greeting() const { return m_greeting; }

    bool isEmpty() const { return m_idle.isEmpty() && m_moods.isEmpty(); }
    bool hasMood(const QString &mood) const { return !m_moods.value(mood).isEmpty(); }

private:
    QHash<QString, QStringList> m_moods;
    QHash<QString, QStringList> m_species;
    QStringList m_idle;
    QStringList m_owlFacts;
    QString m_greeting = QStringLiteral("what's the plan for today?");
};

} // namespace compass
