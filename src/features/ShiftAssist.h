#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class VehicleData;

// シフトアップタイミングの表示。
//  stage 0: なし / 1: 接近 (目標の approachRpm 手前から) / 2: シフト / 3: レッドゾーン到達
class ShiftAssist : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ShiftAssist is provided by Cluster")

    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY settingsChanged)
    Q_PROPERTY(double targetRpm READ targetRpm WRITE setTargetRpm NOTIFY settingsChanged)
    Q_PROPERTY(double approachRpm READ approachRpm WRITE setApproachRpm NOTIFY settingsChanged)
    Q_PROPERTY(double redlineRpm READ redlineRpm WRITE setRedlineRpm NOTIFY settingsChanged)
    Q_PROPERTY(int topGear READ topGear WRITE setTopGear NOTIFY settingsChanged)
    Q_PROPERTY(bool autoFromSource READ autoFromSource WRITE setAutoFromSource NOTIFY settingsChanged)
    Q_PROPERTY(bool autoActive READ autoActive NOTIFY settingsChanged)
    Q_PROPERTY(int stage READ stage NOTIFY stateChanged)
    Q_PROPERTY(double progress READ progress NOTIFY stateChanged)
    Q_PROPERTY(bool overRev READ overRev NOTIFY stateChanged)

public:
    explicit ShiftAssist(VehicleData *vehicle, QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool e);
    double targetRpm() const { return m_target; }
    void setTargetRpm(double rpm);
    double approachRpm() const { return m_approach; }
    void setApproachRpm(double rpm);
    double redlineRpm() const { return m_redline; }
    void setRedlineRpm(double rpm);
    int topGear() const { return m_topGear; }
    void setTopGear(int g);
    bool autoFromSource() const { return m_autoFromSource; }
    void setAutoFromSource(bool on);
    bool autoActive() const { return m_autoActive; }

    // データソースが申告したレッドゾーンを一時的に適用する (設定ファイルには保存しない)
    void applyAutoLimits(double redlineRpm);
    // 保存済みの設定値に戻す
    void clearAutoLimits();

    int stage() const { return m_stage; }
    double progress() const { return m_progress; }
    bool overRev() const { return m_overRev; }

signals:
    void settingsChanged();
    void stateChanged();

private:
    void update();
    void persist();
    void loadSaved();

    VehicleData *m_vehicle;
    bool m_enabled = true;
    double m_target = 6800.0;
    double m_approach = 800.0;
    double m_redline = 7500.0;
    int m_topGear = 5;
    int m_stage = 0;
    double m_progress = 0.0;
    bool m_overRev = false;
    bool m_autoFromSource = true;
    bool m_autoActive = false;
    double m_lastAutoRedline = 0.0;
};
