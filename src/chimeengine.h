#ifndef CHIMEENGINE_H
#define CHIMEENGINE_H

#include <QObject>
#include <QMediaPlayer>
#include <QProcess>
#include <QString>

class ChimeSettings;

class ChimeEngine : public QObject
{
    Q_OBJECT

public:
    explicit ChimeEngine(ChimeSettings *settings, QObject *parent = nullptr);
    ~ChimeEngine() override;

    // Device profile / Do Not Disturb inspection (com.nokia.profiled + dconf)
    Q_INVOKABLE QString currentProfile() const;
    Q_INVOKABLE QString profileValue(const QString &profile, const QString &key) const;
    Q_INVOKABLE int ringerVolumePercent() const;
    Q_INVOKABLE bool isRingerMuted() const;
    Q_INVOKABLE QString systemVibrationModeText() const;
    Q_INVOKABLE bool shouldVibrateForSystem() const;
    Q_INVOKABLE QString ringerStatusSummary() const;
    Q_INVOKABLE bool isDoNotDisturbActive() const;
    Q_INVOKABLE bool shouldSkipForDnd() const;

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
    void playWithPaplayFallback(const QString &filePath, bool useRingerVolume);
    bool canPlayWithPaplay(const QString &filePath) const;
    bool playWithPaplay(const QString &filePath, bool useRingerVolume);
    void applyAudioRole(bool useRingerVolume);
    bool fireSysfsPulse(int durationMs);
    void fireNgfdPulse(qreal intensity, int durationMs);
    void checkHeadlessDone();

    ChimeSettings *m_settings;
    QMediaPlayer *m_player;
    QProcess *m_paplayProcess;
    QString m_currentAudioPath;

    bool m_headlessMode;
    bool m_audioPending;
    bool m_vibrationPending;
};

#endif // CHIMEENGINE_H
