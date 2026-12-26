#ifndef CHIMESETTINGS_H
#define CHIMESETTINGS_H

#include <QObject>
#include <QSettings>
#include <QString>
#include <QVariantList>

class ChimeSettings : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(int intervalMinutes READ intervalMinutes WRITE setIntervalMinutes NOTIFY intervalMinutesChanged)
    Q_PROPERTY(QString soundMode READ soundMode WRITE setSoundMode NOTIFY soundChanged)
    Q_PROPERTY(QString customSoundPath READ customSoundPath WRITE setCustomSoundPath NOTIFY soundChanged)
    Q_PROPERTY(QString bundledSoundPath READ bundledCuckooPath CONSTANT)
    Q_PROPERTY(QString resolvedSoundPath READ resolvedSoundPath NOTIFY soundChanged)
    Q_PROPERTY(QString soundDisplayName READ soundDisplayName NOTIFY soundChanged)
    Q_PROPERTY(bool syncWithRingerVolume READ syncWithRingerVolume WRITE setSyncWithRingerVolume NOTIFY syncWithRingerVolumeChanged)
    Q_PROPERTY(bool obeyDoNotDisturb READ obeyDoNotDisturb WRITE setObeyDoNotDisturb NOTIFY obeyDoNotDisturbChanged)
    Q_PROPERTY(bool bannerEnabled READ bannerEnabled WRITE setBannerEnabled NOTIFY bannerEnabledChanged)
    Q_PROPERTY(int vibrationPattern READ vibrationPattern WRITE setVibrationPattern NOTIFY vibrationPatternChanged)
    Q_PROPERTY(bool vibrationEnabled READ vibrationEnabled NOTIFY vibrationPatternChanged)
    Q_PROPERTY(int vibrationStrength READ vibrationStrength WRITE setVibrationStrength NOTIFY vibrationStrengthChanged)
    Q_PROPERTY(int vibrationPulseCount READ vibrationPulseCount NOTIFY vibrationChanged)
    Q_PROPERTY(int vibrationDurationMs READ vibrationDurationMs NOTIFY vibrationChanged)
    Q_PROPERTY(int vibrationGapMs READ vibrationGapMs NOTIFY vibrationChanged)
    Q_PROPERTY(QString nextChimeText READ nextChimeText NOTIFY scheduleParametersChanged)

public:
    enum VibrationPattern {
        PatternOff = 0,
        PatternSingleShort = 1,
        PatternSingleLong = 2,
        PatternDoubleShort = 3,
        PatternDoubleLong = 4
    };
    Q_ENUM(VibrationPattern)

    enum VibrationStrength {
        StrengthLight = 0,
        StrengthMedium = 1,
        StrengthStrong = 2
    };
    Q_ENUM(VibrationStrength)

    explicit ChimeSettings(QObject *parent = nullptr);

    static QString configFilePath();
    static QString bundledCuckooPath();

    bool enabled() const;
    void setEnabled(bool enabled);

    int intervalMinutes() const;
    void setIntervalMinutes(int minutes);

    QString soundMode() const;
    void setSoundMode(const QString &mode);

    QString customSoundPath() const;
    void setCustomSoundPath(const QString &path);

    QString resolvedSoundPath() const;
    QString soundDisplayName() const;

    bool syncWithRingerVolume() const;
    void setSyncWithRingerVolume(bool sync);

    bool obeyDoNotDisturb() const;
    void setObeyDoNotDisturb(bool obey);

    bool bannerEnabled() const;
    void setBannerEnabled(bool enabled);

    int vibrationPattern() const;
    void setVibrationPattern(int pattern);

    bool vibrationEnabled() const;

    int vibrationStrength() const;
    void setVibrationStrength(int strength);

    int vibrationPulseCount() const;
    int vibrationDurationMs() const;
    int vibrationGapMs() const;

    QString nextChimeText() const;

    Q_INVOKABLE void reload();
    Q_INVOKABLE QString formatBannerSummary(bool isTest = false) const;
    Q_INVOKABLE int secondsUntilNextBoundary() const;
    Q_INVOKABLE QString computeNextChimeText() const;

    // Deduplication helper so overlapping scheduler wakes never double-fire in the same minute
    bool claimMinuteSlot();

signals:
    void enabledChanged();
    void intervalMinutesChanged();
    void soundChanged();
    void syncWithRingerVolumeChanged();
    void obeyDoNotDisturbChanged();
    void bannerEnabledChanged();
    void vibrationPatternChanged();
    void vibrationStrengthChanged();
    void vibrationChanged();
    void scheduleParametersChanged();

private:
    void loadFromDisk();
    void saveValue(const QString &key, const QVariant &value);
    static int sanitizeInterval(int minutes);
    static int sanitizePattern(int pattern);
    static int sanitizeStrength(int strength);
    static QString sanitizeSoundMode(const QString &mode);

    bool m_enabled;
    int m_intervalMinutes;
    QString m_soundMode;
    QString m_customSoundPath;
    bool m_syncWithRingerVolume;
    bool m_obeyDoNotDisturb;
    bool m_bannerEnabled;
    int m_vibrationPattern;
    int m_vibrationStrength;
};

#endif // CHIMESETTINGS_H
