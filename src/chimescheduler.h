#ifndef CHIMESCHEDULER_H
#define CHIMESCHEDULER_H

#include <QObject>
#include <QString>

class ChimeSettings;

class ChimeScheduler : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool timerActive READ timerActive NOTIFY statusChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(QString calendarSpec READ calendarSpec NOTIFY statusChanged)

public:
    explicit ChimeScheduler(ChimeSettings *settings, QObject *parent = nullptr);

    bool timerActive() const;
    QString statusText() const;
    QString calendarSpec() const;

    Q_INVOKABLE bool syncSchedule();
    Q_INVOKABLE void refreshStatus();

    static QString buildOnCalendarLines(int intervalMinutes);

signals:
    void statusChanged();

private:
    QString userSystemdDir() const;
    QString userTimerPath() const;
    QString userServicePath() const;
    bool writeTimerUnit(int intervalMinutes);
    bool ensureServiceUnit();
    bool runSystemctl(const QStringList &args, QString *stdOut = nullptr, QString *stdErr = nullptr) const;

    ChimeSettings *m_settings;
    bool m_timerActive;
    QString m_statusText;
    QString m_calendarSpec;
};

#endif // CHIMESCHEDULER_H
