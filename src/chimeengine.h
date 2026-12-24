#ifndef CHIMEENGINE_H
#define CHIMEENGINE_H

#include <QObject>
#include <QMediaPlayer>
#include <QString>

class ChimeSettings;

class ChimeEngine : public QObject
{
    Q_OBJECT

public:
    explicit ChimeEngine(ChimeSettings *settings, QObject *parent = nullptr);
    ~ChimeEngine() override;

    // Play configured chime sound or a preview file path
    Q_INVOKABLE void playSound(const QString &filePath = QString());
    Q_INVOKABLE void stopSound();

    // Native Sailfish vibration (direct LED transient sysfs + ngfd D-Bus fallback)
    Q_INVOKABLE void triggerVibrationPattern(int pulseCount, int durationMs, int gapMs);
    Q_INVOKABLE void triggerDoubleVibration(qreal intensity, int durationMs, int gapMs);
    Q_INVOKABLE void triggerSingleVibration(qreal intensity, int durationMs);

    // Transient Sailfish banner over org.freedesktop.Notifications D-Bus (for headless --trigger)
    Q_INVOKABLE void sendTransientBannerDbus(const QString &summary, const QString &body);

    // Full headless execution for systemd timer (--trigger / --test)
    void runHeadlessChime(bool isTest);

signals:
    void headlessFinished();

private:
    void playWithPaplayFallback(const QString &filePath);
    bool fireSysfsPulse(int durationMs);
    void fireNgfdPulse(qreal intensity, int durationMs);
    void checkHeadlessDone();

    ChimeSettings *m_settings;
    QMediaPlayer *m_player;
    QString m_currentAudioPath;

    bool m_headlessMode;
    bool m_audioPending;
    bool m_vibrationPending;
};

#endif // CHIMEENGINE_H
