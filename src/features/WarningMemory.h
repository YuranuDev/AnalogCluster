#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QTimer>
#include <QVector>
#include <QtQml/qqmlregistration.h>

// 警告の記録。現在発生中 (active) と過去履歴を同じモデルで区別して保持し、
// アプリ終了後も残るよう JSON に保存する。
class WarningMemory : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("WarningMemory is provided by Cluster")

    Q_PROPERTY(int activeCount READ activeCount NOTIFY summaryChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY summaryChanged)
    Q_PROPERTY(QString topMessage READ topMessage NOTIFY summaryChanged)
    Q_PROPERTY(int topSeverity READ topSeverity NOTIFY summaryChanged)

public:
    enum Severity { Info = 0, Caution = 1, Warning = 2 };
    Q_ENUM(Severity)

    enum Roles {
        CodeRole = Qt::UserRole + 1,
        CategoryRole,
        SeverityRole,
        MessageRole,
        StartedRole,
        EndedRole,
        ActiveRole,
        OccurrencesRole,
        DurationRole
    };

    explicit WarningMemory(QObject *parent = nullptr);
    ~WarningMemory() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int activeCount() const;
    int totalCount() const { return m_entries.size(); }
    QString topMessage() const;
    int topSeverity() const;

    void raise(const QString &code, const QString &category, int severity, const QString &message);
    void clear(const QString &code);
    bool isActive(const QString &code) const;

    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE QStringList activeMessages() const;

signals:
    void summaryChanged();

private:
    struct Entry {
        QString code;
        QString category;
        int severity = Caution;
        QString message;
        QDateTime started;
        QDateTime ended;
        bool active = false;
        bool interrupted = false; // 発生中のままアプリが終了した
        int occurrences = 1;
    };

    int findActive(const QString &code) const;
    void scheduleSave();
    void save() const;
    void load();
    QString storagePath() const;
    static QString formatTime(const QDateTime &t);

    QVector<Entry> m_entries; // 新しい順
    QTimer m_saveTimer;
    static constexpr int kMaxEntries = 300;
};
