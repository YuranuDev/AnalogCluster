#include "WarningMemory.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace {
constexpr qint64 kRecurrenceMergeMs = 5000; // 5秒以内の再発は同一エントリにまとめる (チャタリング対策)
}

WarningMemory::WarningMemory(QObject *parent)
    : QAbstractListModel(parent)
{
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(2000);
    connect(&m_saveTimer, &QTimer::timeout, this, &WarningMemory::save);
    load();
}

WarningMemory::~WarningMemory()
{
    save();
}

int WarningMemory::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant WarningMemory::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};
    const Entry &e = m_entries.at(index.row());
    switch (role) {
    case CodeRole:        return e.code;
    case CategoryRole:    return e.category;
    case SeverityRole:    return e.severity;
    case MessageRole:     return e.message;
    case StartedRole:     return formatTime(e.started);
    case EndedRole:       return e.active ? QStringLiteral("発生中") : (e.interrupted ? QStringLiteral("(電源断)") : formatTime(e.ended));
    case ActiveRole:      return e.active;
    case OccurrencesRole: return e.occurrences;
    case DurationRole: {
        if (e.interrupted)
            return QStringLiteral("—");
        const QDateTime end = e.active ? QDateTime::currentDateTime() : e.ended;
        const qint64 s = std::max<qint64>(0, e.started.secsTo(end));
        return QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> WarningMemory::roleNames() const
{
    return {
        {CodeRole, "code"},
        {CategoryRole, "category"},
        {SeverityRole, "severity"},
        {MessageRole, "message"},
        {StartedRole, "started"},
        {EndedRole, "ended"},
        {ActiveRole, "active"},
        {OccurrencesRole, "occurrences"},
        {DurationRole, "duration"},
    };
}

int WarningMemory::activeCount() const
{
    int n = 0;
    for (const Entry &e : m_entries)
        n += e.active ? 1 : 0;
    return n;
}

QString WarningMemory::topMessage() const
{
    // 重大度が高いものを優先し、同じ重大度なら新しいもの
    const Entry *best = nullptr;
    for (const Entry &e : m_entries) {
        if (!e.active)
            continue;
        if (!best || e.severity > best->severity)
            best = &e;
    }
    return best ? best->message : QString();
}

int WarningMemory::topSeverity() const
{
    int s = -1;
    for (const Entry &e : m_entries)
        if (e.active)
            s = std::max(s, e.severity);
    return s;
}

int WarningMemory::findActive(const QString &code) const
{
    for (int i = 0; i < m_entries.size(); ++i)
        if (m_entries[i].active && m_entries[i].code == code)
            return i;
    return -1;
}

bool WarningMemory::isActive(const QString &code) const
{
    return findActive(code) >= 0;
}

void WarningMemory::raise(const QString &code, const QString &category, int severity, const QString &message)
{
    const int i = findActive(code);
    if (i >= 0) {
        Entry &e = m_entries[i];
        if (e.severity == severity && e.message == message)
            return;
        e.severity = std::max(e.severity, severity); // 履歴としては最大重大度を残す
        e.message = message;
        emit dataChanged(index(i), index(i));
        emit summaryChanged();
        scheduleSave();
        return;
    }

    // 直前に解除された同じ警告の再発ならまとめる
    const QDateTime now = QDateTime::currentDateTime();
    for (int j = 0; j < m_entries.size(); ++j) {
        Entry &e = m_entries[j];
        if (e.code != code || e.active || e.interrupted)
            continue;
        if (e.ended.isValid() && e.ended.msecsTo(now) <= kRecurrenceMergeMs) {
            e.active = true;
            e.ended = QDateTime();
            e.severity = std::max(e.severity, severity);
            e.message = message;
            ++e.occurrences;
            emit dataChanged(index(j), index(j));
            emit summaryChanged();
            scheduleSave();
            return;
        }
        break; // 同じコードの最新の履歴だけを見る
    }

    Entry e;
    e.code = code;
    e.category = category;
    e.severity = severity;
    e.message = message;
    e.started = now;
    e.active = true;
    beginInsertRows(QModelIndex(), 0, 0);
    m_entries.prepend(e);
    endInsertRows();

    // 上限を超えたら古い履歴 (解除済み) から捨てる
    while (m_entries.size() > kMaxEntries) {
        int victim = -1;
        for (int k = m_entries.size() - 1; k >= 0; --k) {
            if (!m_entries[k].active) {
                victim = k;
                break;
            }
        }
        if (victim < 0)
            break;
        beginRemoveRows(QModelIndex(), victim, victim);
        m_entries.removeAt(victim);
        endRemoveRows();
    }
    emit summaryChanged();
    scheduleSave();
}

void WarningMemory::clear(const QString &code)
{
    const int i = findActive(code);
    if (i < 0)
        return;
    Entry &e = m_entries[i];
    e.active = false;
    e.ended = QDateTime::currentDateTime();
    emit dataChanged(index(i), index(i));
    emit summaryChanged();
    scheduleSave();
}

void WarningMemory::clearHistory()
{
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries[i].active)
            continue;
        beginRemoveRows(QModelIndex(), i, i);
        m_entries.removeAt(i);
        endRemoveRows();
    }
    emit summaryChanged();
    scheduleSave();
}

QStringList WarningMemory::activeMessages() const
{
    QStringList out;
    for (const Entry &e : m_entries)
        if (e.active)
            out << e.message;
    return out;
}

void WarningMemory::scheduleSave()
{
    m_saveTimer.start();
}

QString WarningMemory::storagePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dir + QStringLiteral("/warning_history.json");
}

QString WarningMemory::formatTime(const QDateTime &t)
{
    return t.isValid() ? t.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")) : QStringLiteral("—");
}

void WarningMemory::save() const
{
    const QString path = storagePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QJsonArray arr;
    for (const Entry &e : m_entries) {
        QJsonObject o;
        o[QStringLiteral("code")] = e.code;
        o[QStringLiteral("category")] = e.category;
        o[QStringLiteral("severity")] = e.severity;
        o[QStringLiteral("message")] = e.message;
        o[QStringLiteral("started")] = e.started.toString(Qt::ISODateWithMs);
        o[QStringLiteral("ended")] = e.ended.isValid() ? e.ended.toString(Qt::ISODateWithMs) : QString();
        o[QStringLiteral("active")] = e.active;
        o[QStringLiteral("interrupted")] = e.interrupted;
        o[QStringLiteral("occurrences")] = e.occurrences;
        arr.append(o);
    }
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return;
    f.write(QJsonDocument(arr).toJson(QJsonDocument::Compact));
    f.commit();
}

void WarningMemory::load()
{
    QFile f(storagePath());
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonArray arr = QJsonDocument::fromJson(f.readAll()).array();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        Entry e;
        e.code = o.value(QStringLiteral("code")).toString();
        e.category = o.value(QStringLiteral("category")).toString();
        e.severity = o.value(QStringLiteral("severity")).toInt(Caution);
        e.message = o.value(QStringLiteral("message")).toString();
        e.started = QDateTime::fromString(o.value(QStringLiteral("started")).toString(), Qt::ISODateWithMs);
        e.ended = QDateTime::fromString(o.value(QStringLiteral("ended")).toString(), Qt::ISODateWithMs);
        e.occurrences = o.value(QStringLiteral("occurrences")).toInt(1);
        // 前回起動時に発生中だったものは「現在の警告」ではなく履歴として扱う
        e.interrupted = o.value(QStringLiteral("interrupted")).toBool() || o.value(QStringLiteral("active")).toBool();
        e.active = false;
        if (!e.code.isEmpty() && e.started.isValid())
            m_entries.append(e);
        if (m_entries.size() >= kMaxEntries)
            break;
    }
}
