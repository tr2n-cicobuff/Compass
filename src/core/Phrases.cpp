// Phrases.cpp

#include "Phrases.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

namespace compass {

namespace {

QStringList toStrings(const QJsonValue &v)
{
    QStringList out;
    for (const QJsonValue &item : v.toArray()) {
        const QString s = item.toString().trimmed();
        if (!s.isEmpty())
            out << s;
    }
    return out;
}

QHash<QString, QStringList> toGroups(const QJsonValue &v)
{
    QHash<QString, QStringList> out;
    const QJsonObject o = v.toObject();
    for (auto it = o.begin(); it != o.end(); ++it)
        out.insert(it.key(), toStrings(it.value()));
    return out;
}

const QString &randomOf(const QStringList &list, QRandomGenerator &rng)
{
    return list.at(rng.bounded(int(list.size())));
}

} // namespace

Phrases Phrases::fromJson(const QJsonObject &json)
{
    Phrases p;
    p.m_moods = toGroups(json.value(QLatin1String("moods")));
    p.m_species = toGroups(json.value(QLatin1String("species")));
    p.m_idle = toStrings(json.value(QLatin1String("idle")));
    p.m_owlFacts = toStrings(json.value(QLatin1String("owlFacts")));
    const QString greeting = json.value(QLatin1String("greeting")).toString();
    if (!greeting.isEmpty())
        p.m_greeting = greeting;
    return p;
}

Phrases Phrases::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return fromJson(QJsonDocument::fromJson(file.readAll()).object());
}

QString Phrases::pick(const QString &mood, const QString &mascot, QRandomGenerator &rng) const
{
    if (mascot == QLatin1String("owl") && !m_owlFacts.isEmpty() && rng.bounded(100) < 12)
        return randomOf(m_owlFacts, rng);

    const auto moodLines = m_moods.constFind(mood);
    if (moodLines != m_moods.cend() && !moodLines->isEmpty())
        return randomOf(*moodLines, rng);

    // Regular phrase: common ones plus the chosen animal's.
    QStringList pool = m_idle;
    pool += m_species.value(mascot);
    if (pool.isEmpty())
        return QStringLiteral("hi!");
    return randomOf(pool, rng);
}

} // namespace compass
