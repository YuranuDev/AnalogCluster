#pragma once

#include <QAbstractListModel>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class VehicleData;

// センサーごとの通信状態・更新時刻・更新レート・異常回数を一覧にする診断モデル。
// 画面に表示している間 (active == true) だけ定期更新する。
class SensorDiagnostics : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("SensorDiagnostics is provided by Cluster")

    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int okCount READ okCount NOTIFY summaryChanged)
    Q_PROPERTY(int faultCount READ faultCount NOTIFY summaryChanged)

public:
    enum Roles {
        KeyRole = Qt::UserRole + 1,
        NameRole,
        UnitRole,
        ValueTextRole,
        StatusRole,
        StatusTextRole,
        CategoryRole,
        AgeTextRole,
        RateTextRole,
        UpdateCountRole,
        FaultCountRole,
        LastUpdateRole,
        ReasonRole
    };

    explicit SensorDiagnostics(VehicleData *vehicle, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool active() const { return m_timer.isActive(); }
    void setActive(bool a);
    int okCount() const;
    int faultCount() const;

signals:
    void activeChanged();
    void summaryChanged();

private:
    VehicleData *m_vehicle;
    QTimer m_timer;
};
