#include "chimesettings.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

ChimeSettings::ChimeSettings(QObject *parent)
    : QObject(parent)
    , m_enabled(true)
    , m_intervalMinutes(60)
    , m_soundMode(QStringLiteral("default"))
    , m_customSoundPath()
    , m_syncWithRingerVolume(true)
    , m_obeyDoNotDisturb(true)
    , m_bannerEnabled(true)
    , m_vibrationPattern(PatternDoubleShort)
    , m_vibrationStrength(StrengthMedium)
{
    loadFromDisk();
}

QString ChimeSettings::configFilePath()
{
    const QString configBase = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString dirPath = configBase.isEmpty()
            ? QDir::homePath() + QStringLiteral("/.config/harbour-chime")
            : configBase + QStringLiteral("/harbour-chime");
    QDir().mkpath(dirPath);
    return dirPath + QStringLiteral("/chime.conf");
}

QString ChimeSettings::bundledCuckooPath()
{
    const QStringList candidates = {
        QStringLiteral("/usr/share/harbour-chime/sounds/cuckoo.wav"),
        QStringLiteral("/usr/share/harbour-chime/sounds/cuckoo.ogg"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/../share/harbour-chime/sounds/cuckoo.wav"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/sounds/cuckoo.wav")
    };
    for (const QString &candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            return QFileInfo(candidate).canonicalFilePath();
        }
    }
    return QStringLiteral("/usr/share/harbour-chime/sounds/cuckoo.wav");
}

void ChimeSettings::reload()
{
    loadFromDisk();
    emit enabledChanged();
    emit intervalMinutesChanged();
    emit soundChanged();
    emit syncWithRingerVolumeChanged();
    emit obeyDoNotDisturbChanged();
    emit bannerEnabledChanged();
    emit vibrationPatternChanged();
    emit vibrationStrengthChanged();
    emit vibrationChanged();
    emit scheduleParametersChanged();
}

void ChimeSettings::loadFromDisk()
{
    QSettings settings(configFilePath(), QSettings::IniFormat);
    m_enabled = settings.value(QStringLiteral("chime/enabled"), true).toBool();
    m_intervalMinutes = sanitizeInterval(settings.value(QStringLiteral("chime/intervalMinutes"), 60).toInt());
    m_soundMode = sanitizeSoundMode(settings.value(QStringLiteral("chime/soundMode"), QStringLiteral("default")).toString());
    m_customSoundPath = settings.value(QStringLiteral("chime/customSoundPath"), QString()).toString();
    m_syncWithRingerVolume = settings.value(QStringLiteral("chime/syncWithRingerVolume"), true).toBool();
    m_obeyDoNotDisturb = settings.value(QStringLiteral("chime/obeyDoNotDisturb"), true).toBool();
    m_bannerEnabled = settings.value(QStringLiteral("chime/bannerEnabled"), true).toBool();

    if (settings.contains(QStringLiteral("chime/vibrationPattern"))) {
        m_vibrationPattern = sanitizePattern(settings.value(QStringLiteral("chime/vibrationPattern"), PatternDoubleShort).toInt());
    } else {
        // Migrate cleanly from earlier boolean vibrationEnabled config
        const bool legacyEnabled = settings.value(QStringLiteral("chime/vibrationEnabled"), true).toBool();
        m_vibrationPattern = legacyEnabled ? PatternDoubleShort : PatternOff;
    }

    m_vibrationStrength = sanitizeStrength(settings.value(QStringLiteral("chime/vibrationStrength"), StrengthMedium).toInt());
}

void ChimeSettings::saveValue(const QString &key, const QVariant &value)
{
    QSettings settings(configFilePath(), QSettings::IniFormat);
    settings.setValue(key, value);
    settings.sync();
}

int ChimeSettings::sanitizeInterval(int minutes)
{
    switch (minutes) {
    case 15:
    case 30:
    case 45:
    case 60:
        return minutes;
    default:
        return 60;
    }
}

int ChimeSettings::sanitizePattern(int pattern)
{
    if (pattern < PatternOff || pattern > PatternDoubleLong) {
        return PatternDoubleShort;
    }
    return pattern;
}

int ChimeSettings::sanitizeStrength(int strength)
{
    if (strength < StrengthLight || strength > StrengthStrong) {
        return StrengthMedium;
    }
    return strength;
}

QString ChimeSettings::sanitizeSoundMode(const QString &mode)
{
    if (mode == QLatin1String("custom") || mode == QLatin1String("none")) {
        return mode;
    }
    return QStringLiteral("default");
}

bool ChimeSettings::enabled() const
{
    return m_enabled;
}

void ChimeSettings::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    saveValue(QStringLiteral("chime/enabled"), m_enabled);
    emit enabledChanged();
    emit scheduleParametersChanged();
}

int ChimeSettings::intervalMinutes() const
{
    return m_intervalMinutes;
}

void ChimeSettings::setIntervalMinutes(int minutes)
{
    const int sanitized = sanitizeInterval(minutes);
    if (m_intervalMinutes == sanitized) {
        return;
    }
    m_intervalMinutes = sanitized;
    saveValue(QStringLiteral("chime/intervalMinutes"), m_intervalMinutes);
    emit intervalMinutesChanged();
    emit scheduleParametersChanged();
}

QString ChimeSettings::soundMode() const
{
    return m_soundMode;
}

void ChimeSettings::setSoundMode(const QString &mode)
{
    const QString sanitized = sanitizeSoundMode(mode);
    if (m_soundMode == sanitized) {
        return;
    }
    m_soundMode = sanitized;
    saveValue(QStringLiteral("chime/soundMode"), m_soundMode);
    emit soundChanged();
}

QString ChimeSettings::customSoundPath() const
{
    return m_customSoundPath;
}

void ChimeSettings::setCustomSoundPath(const QString &path)
{
    QString cleanPath = path;
    if (cleanPath.startsWith(QStringLiteral("file://"))) {
        cleanPath = cleanPath.mid(7);
    }
    if (m_customSoundPath == cleanPath && m_soundMode == QLatin1String("custom")) {
        return;
    }
    m_customSoundPath = cleanPath;
    saveValue(QStringLiteral("chime/customSoundPath"), m_customSoundPath);
    if (!m_customSoundPath.isEmpty()) {
        m_soundMode = QStringLiteral("custom");
        saveValue(QStringLiteral("chime/soundMode"), m_soundMode);
    }
    emit soundChanged();
}

QString ChimeSettings::resolvedSoundPath() const
{
    if (m_soundMode == QLatin1String("none")) {
        return QString();
    }
    if (m_soundMode == QLatin1String("custom") && !m_customSoundPath.isEmpty() && QFileInfo::exists(m_customSoundPath)) {
        return m_customSoundPath;
    }
    return bundledCuckooPath();
}

QString ChimeSettings::soundDisplayName() const
{
    if (m_soundMode == QLatin1String("none")) {
        return tr("Silent");
    }
    if (m_soundMode == QLatin1String("custom") && !m_customSoundPath.isEmpty()) {
        const QFileInfo fi(m_customSoundPath);
        if (fi.exists()) {
            return fi.fileName();
        }
    }
    return tr("Default chime");
}

bool ChimeSettings::syncWithRingerVolume() const
{
    return m_syncWithRingerVolume;
}

void ChimeSettings::setSyncWithRingerVolume(bool sync)
{
    if (m_syncWithRingerVolume == sync) {
        return;
    }
    m_syncWithRingerVolume = sync;
    saveValue(QStringLiteral("chime/syncWithRingerVolume"), m_syncWithRingerVolume);
    emit syncWithRingerVolumeChanged();
}

bool ChimeSettings::obeyDoNotDisturb() const
{
    return m_obeyDoNotDisturb;
}

void ChimeSettings::setObeyDoNotDisturb(bool obey)
{
    if (m_obeyDoNotDisturb == obey) {
        return;
    }
    m_obeyDoNotDisturb = obey;
    saveValue(QStringLiteral("chime/obeyDoNotDisturb"), m_obeyDoNotDisturb);
    emit obeyDoNotDisturbChanged();
}

bool ChimeSettings::bannerEnabled() const
{
    return m_bannerEnabled;
}

void ChimeSettings::setBannerEnabled(bool enabled)
{
    if (m_bannerEnabled == enabled) {
        return;
    }
    m_bannerEnabled = enabled;
    saveValue(QStringLiteral("chime/bannerEnabled"), m_bannerEnabled);
    emit bannerEnabledChanged();
}

int ChimeSettings::vibrationPattern() const
{
    return m_vibrationPattern;
}

void ChimeSettings::setVibrationPattern(int pattern)
{
    const int sanitized = sanitizePattern(pattern);
    if (m_vibrationPattern == sanitized) {
        return;
    }
    m_vibrationPattern = sanitized;
    saveValue(QStringLiteral("chime/vibrationPattern"), m_vibrationPattern);
    emit vibrationPatternChanged();
    emit vibrationChanged();
}

bool ChimeSettings::vibrationEnabled() const
{
    return m_vibrationPattern != PatternOff;
}

int ChimeSettings::vibrationStrength() const
{
    return m_vibrationStrength;
}

void ChimeSettings::setVibrationStrength(int strength)
{
    const int sanitized = sanitizeStrength(strength);
    if (m_vibrationStrength == sanitized) {
        return;
    }
    m_vibrationStrength = sanitized;
    saveValue(QStringLiteral("chime/vibrationStrength"), m_vibrationStrength);
    emit vibrationStrengthChanged();
    emit vibrationChanged();
}

int ChimeSettings::vibrationPulseCount() const
{
    switch (m_vibrationPattern) {
    case PatternOff:
        return 0;
    case PatternSingleShort:
    case PatternSingleLong:
        return 1;
    case PatternDoubleShort:
    case PatternDoubleLong:
    default:
        return 2;
    }
}

int ChimeSettings::vibrationDurationMs() const
{
    // Callback 8020 /sys/class/leds/vibrator is duration-only, so Light / Medium / Strong
    // map cleanly to distinct pulse lengths for both short and long patterns.
    const bool isLong = (m_vibrationPattern == PatternSingleLong || m_vibrationPattern == PatternDoubleLong);
    if (isLong) {
        switch (m_vibrationStrength) {
        case StrengthLight:
            return 120;
        case StrengthStrong:
            return 320;
        case StrengthMedium:
        default:
            return 200;
        }
    }

    switch (m_vibrationStrength) {
    case StrengthLight:
        return 35;
    case StrengthStrong:
        return 110;
    case StrengthMedium:
    default:
        return 65;
    }
}

int ChimeSettings::vibrationGapMs() const
{
    const bool isLong = (m_vibrationPattern == PatternSingleLong || m_vibrationPattern == PatternDoubleLong);
    return isLong ? 150 : 115;
}

QString ChimeSettings::formatBannerSummary(bool isTest) const
{
    const QString timeStr = QTime::currentTime().toString(QStringLiteral("HH:mm"));
    return isTest ? tr("Chime Test • %1").arg(timeStr) : tr("Chime • %1").arg(timeStr);
}

int ChimeSettings::secondsUntilNextBoundary() const
{
    const QDateTime now = QDateTime::currentDateTime();
    const int minsSinceMidnight = now.time().hour() * 60 + now.time().minute();
    const int secsIntoMinute = now.time().second();
    const int totalSecsToday = minsSinceMidnight * 60 + secsIntoMinute;
    const int intervalSecs = m_intervalMinutes * 60;

    int remaining = intervalSecs - (totalSecsToday % intervalSecs);
    if (remaining <= 0) {
        remaining = intervalSecs;
    }
    return remaining;
}

QString ChimeSettings::computeNextChimeText() const
{
    if (!m_enabled) {
        return QString();
    }
    const QDateTime next = QDateTime::currentDateTime().addSecs(secondsUntilNextBoundary());
    return next.time().toString(QStringLiteral("HH:mm"));
}

QString ChimeSettings::nextChimeText() const
{
    return computeNextChimeText();
}

bool ChimeSettings::claimMinuteSlot()
{
    const qint64 minuteSlot = QDateTime::currentMSecsSinceEpoch() / 60000;
    QSettings settings(configFilePath(), QSettings::IniFormat);
    const qint64 lastSlot = settings.value(QStringLiteral("runtime/lastTriggeredMinute"), -1).toLongLong();
    if (lastSlot == minuteSlot) {
        return false;
    }
    settings.setValue(QStringLiteral("runtime/lastTriggeredMinute"), minuteSlot);
    settings.sync();
    return true;
}
