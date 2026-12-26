#include "chimeengine.h"
#include "chimesettings.h"

#include <QAudio>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusReply>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

ChimeEngine::ChimeEngine(ChimeSettings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_player(new QMediaPlayer(this))
    , m_paplayProcess(nullptr)
    , m_headlessMode(false)
    , m_audioPending(false)
    , m_vibrationPending(false)
{
    applyAudioRole(m_settings ? m_settings->syncWithRingerVolume() : false);
    m_player->setVolume(100);

    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia || status == QMediaPlayer::InvalidMedia) {
            if (status == QMediaPlayer::InvalidMedia && !m_currentAudioPath.isEmpty()) {
                const bool useRinger = m_settings && m_settings->syncWithRingerVolume();
                playWithPaplayFallback(m_currentAudioPath, useRinger);
            }
            if (m_headlessMode && m_audioPending) {
                m_audioPending = false;
                checkHeadlessDone();
            }
        }
    });

    connect(m_player, static_cast<void (QMediaPlayer::*)(QMediaPlayer::Error)>(&QMediaPlayer::error),
            this, [this](QMediaPlayer::Error err) {
        if (err != QMediaPlayer::NoError) {
            qWarning() << "ChimeEngine: QMediaPlayer error:" << m_player->errorString();
            if (!m_currentAudioPath.isEmpty()) {
                const bool useRinger = m_settings && m_settings->syncWithRingerVolume();
                playWithPaplayFallback(m_currentAudioPath, useRinger);
            }
            if (m_headlessMode && m_audioPending) {
                m_audioPending = false;
                checkHeadlessDone();
            }
        }
    });
}

ChimeEngine::~ChimeEngine()
{
    stopSound();
}

void ChimeEngine::applyAudioRole(bool useRingerVolume)
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    m_player->setAudioRole(useRingerVolume ? QAudio::NotificationRole : QAudio::MusicRole);
#else
    Q_UNUSED(useRingerVolume);
#endif
}

QString ChimeEngine::currentProfile() const
{
    QDBusInterface profiled(
        QStringLiteral("com.nokia.profiled"),
        QStringLiteral("/com/nokia/profiled"),
        QStringLiteral("com.nokia.profiled"),
        QDBusConnection::sessionBus()
    );
    if (!profiled.isValid()) {
        return QString();
    }
    QDBusReply<QString> reply = profiled.call(QStringLiteral("get_profile"));
    return reply.isValid() ? reply.value() : QString();
}

QString ChimeEngine::profileValue(const QString &profile, const QString &key) const
{
    if (profile.isEmpty() || key.isEmpty()) {
        return QString();
    }
    QDBusInterface profiled(
        QStringLiteral("com.nokia.profiled"),
        QStringLiteral("/com/nokia/profiled"),
        QStringLiteral("com.nokia.profiled"),
        QDBusConnection::sessionBus()
    );
    if (!profiled.isValid()) {
        return QString();
    }
    QDBusReply<QString> reply = profiled.call(QStringLiteral("get_value"), profile, key);
    return reply.isValid() ? reply.value() : QString();
}

int ChimeEngine::ringerVolumePercent() const
{
    const QString profile = currentProfile();
    if (profile.isEmpty() || profile == QLatin1String("silent")) {
        return 0;
    }
    const QString vol = profileValue(profile, QStringLiteral("ringing.alert.volume"));
    return qBound(0, vol.toInt(), 100);
}

bool ChimeEngine::isRingerMuted() const
{
    const QString profile = currentProfile();
    if (profile.isEmpty()) {
        return false;
    }
    if (profile == QLatin1String("silent")) {
        return true;
    }

    const QString type = profileValue(profile, QStringLiteral("ringing.alert.type"));
    if (type == QLatin1String("Silent")) {
        return true;
    }

    const QString vol = profileValue(profile, QStringLiteral("ringing.alert.volume"));
    if (vol.toInt() <= 0) {
        return true;
    }

    return false;
}

QString ChimeEngine::systemVibrationModeText() const
{
    // Sailfish OS 4-way Vibration setting is encoded as vibrating.alert.enabled
    // under both "general" and "silent" profiles in com.nokia.profiled.
    const bool vibGeneral = (profileValue(QStringLiteral("general"), QStringLiteral("vibrating.alert.enabled")) == QLatin1String("On"));
    const bool vibSilent = (profileValue(QStringLiteral("silent"), QStringLiteral("vibrating.alert.enabled")) == QLatin1String("On"));

    if (vibGeneral && vibSilent) {
        return tr("Always");
    }
    if (!vibGeneral && vibSilent) {
        return tr("Only when silent");
    }
    if (vibGeneral && !vibSilent) {
        return tr("Only when sounds on");
    }
    return tr("Never");
}

bool ChimeEngine::shouldVibrateForSystem() const
{
    const QString profile = isRingerMuted() ? QStringLiteral("silent") : currentProfile();
    if (profile.isEmpty()) {
        return true;
    }
    const QString vib = profileValue(profile, QStringLiteral("vibrating.alert.enabled"));
    if (vib.isEmpty()) {
        return true;
    }
    return vib == QLatin1String("On");
}

QString ChimeEngine::ringerStatusSummary() const
{
    const QString ringerText = isRingerMuted()
            ? tr("Silent")
            : tr("%1%").arg(ringerVolumePercent());
    return tr("Ringer: %1 • Vibration: %2").arg(ringerText, systemVibrationModeText());
}

bool ChimeEngine::isDoNotDisturbActive() const
{
    // Primary source of truth on Sailfish OS 5.3 / Lipstick: dconf /lipstick/do_not_disturb
    // Note: Silent mode is intentionally NOT treated as Do Not Disturb so toast notifications
    // still appear during Silent mode while DND suppresses everything.
    QProcess dconf;
    dconf.start(QStringLiteral("dconf"), { QStringLiteral("read"), QStringLiteral("/lipstick/do_not_disturb") });
    if (dconf.waitForFinished(1500)) {
        const QString out = QString::fromUtf8(dconf.readAllStandardOutput()).trimmed().toLower();
        return out == QLatin1String("true");
    }
    return false;
}

bool ChimeEngine::shouldSkipForDnd() const
{
    if (!m_settings) {
        return false;
    }
    // Always evaluated regardless of Ringer vs Media mode:
    // if Obey Do Not Disturb is ON and /lipstick/do_not_disturb is true,
    // suppress all interruptions (sound, vibration, and toast notification).
    return m_settings->obeyDoNotDisturb() && isDoNotDisturbActive();
}

bool ChimeEngine::canPlayWithPaplay(const QString &filePath) const
{
    const QString suffix = QFileInfo(filePath).suffix().toLower();
    return suffix == QLatin1String("wav")
            || suffix == QLatin1String("ogg")
            || suffix == QLatin1String("oga")
            || suffix == QLatin1String("flac")
            || suffix == QLatin1String("aiff")
            || suffix == QLatin1String("aif")
            || suffix == QLatin1String("au");
}

bool ChimeEngine::playWithPaplay(const QString &filePath, bool useRingerVolume)
{
    if (!QFileInfo::exists(filePath)) {
        return false;
    }

    if (m_paplayProcess) {
        m_paplayProcess->disconnect(this);
        if (m_paplayProcess->state() != QProcess::NotRunning) {
            m_paplayProcess->terminate();
            m_paplayProcess->waitForFinished(200);
        }
        m_paplayProcess->deleteLater();
        m_paplayProcess = nullptr;
    }

    m_paplayProcess = new QProcess(this);
    connect(m_paplayProcess,
            static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
        Q_UNUSED(exitCode);
        Q_UNUSED(exitStatus);
        if (m_paplayProcess) {
            m_paplayProcess->deleteLater();
            m_paplayProcess = nullptr;
        }
        if (m_headlessMode && m_audioPending) {
            m_audioPending = false;
            checkHeadlessDone();
        }
    });

    const QString roleProp = useRingerVolume
            ? QStringLiteral("--property=media.role=notification")
            : QStringLiteral("--property=media.role=music");
    const QString restoreProp = useRingerVolume
            ? QStringLiteral("--property=module-stream-restore.id=x-ringtone-volume")
            : QStringLiteral("--property=module-stream-restore.id=x-media-playback-volume");

    m_paplayProcess->start(QStringLiteral("paplay"), { roleProp, restoreProp, filePath });
    if (!m_paplayProcess->waitForStarted(1000)) {
        qWarning() << "ChimeEngine: failed to start paplay for" << filePath;
        m_paplayProcess->deleteLater();
        m_paplayProcess = nullptr;
        return false;
    }
    return true;
}

void ChimeEngine::playSound(const QString &filePath)
{
    const QString path = filePath.isEmpty() && m_settings
            ? m_settings->resolvedSoundPath()
            : filePath;

    if (path.isEmpty() || !QFileInfo::exists(path)) {
        qWarning() << "ChimeEngine: audio path empty or missing:" << path;
        if (m_headlessMode && m_audioPending) {
            m_audioPending = false;
            checkHeadlessDone();
        }
        return;
    }

    const bool useRinger = m_settings && m_settings->syncWithRingerVolume();
    if (useRinger && isRingerMuted()) {
        qDebug() << "ChimeEngine: ringer is muted; skipping chime audio";
        if (m_headlessMode && m_audioPending) {
            m_audioPending = false;
            checkHeadlessDone();
        }
        return;
    }

    m_currentAudioPath = path;
    stopSound();

    // Use paplay with explicit PulseAudio stream-restore ID for supported formats so
    // Ringer vs Media volume separation is exact on Sailfish OS 5.3.
    if (canPlayWithPaplay(path) && playWithPaplay(path, useRinger)) {
        return;
    }

    applyAudioRole(useRinger);
    m_player->setMedia(QUrl::fromLocalFile(path));
    m_player->play();
}

void ChimeEngine::stopSound()
{
    if (m_paplayProcess) {
        m_paplayProcess->disconnect(this);
        if (m_paplayProcess->state() != QProcess::NotRunning) {
            m_paplayProcess->terminate();
            m_paplayProcess->waitForFinished(200);
        }
        m_paplayProcess->deleteLater();
        m_paplayProcess = nullptr;
    }
    if (m_player) {
        m_player->stop();
    }
}

void ChimeEngine::playWithPaplayFallback(const QString &filePath, bool useRingerVolume)
{
    if (!QFileInfo::exists(filePath)) {
        return;
    }
    const QString roleProp = useRingerVolume
            ? QStringLiteral("--property=media.role=notification")
            : QStringLiteral("--property=media.role=music");
    const QString restoreProp = useRingerVolume
            ? QStringLiteral("--property=module-stream-restore.id=x-ringtone-volume")
            : QStringLiteral("--property=module-stream-restore.id=x-media-playback-volume");
    QProcess::startDetached(
        QStringLiteral("paplay"),
        { roleProp, restoreProp, filePath }
    );
}

static bool writeSysfsValue(const QString &path, const QByteArray &value)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Unbuffered)) {
        return false;
    }
    const qint64 written = file.write(value);
    file.close();
    return written == value.size();
}

bool ChimeEngine::fireSysfsPulse(int durationMs)
{
    // Commodore Callback 8020 uses regulator-vibrator with Linux LED [transient]
    // trigger (/sys/class/leds/vibrator/{state,duration,activate}, group input 0664).
    const int clampedDuration = qBound(15, durationMs, 1000);
    const QString base = QStringLiteral("/sys/class/leds/vibrator/");

    if (!QFileInfo::exists(base + QStringLiteral("activate"))) {
        return false;
    }

    // Ensure transient state is active (1), set exact ms duration, and trigger pulse
    writeSysfsValue(base + QStringLiteral("state"), QByteArrayLiteral("1"));
    if (!writeSysfsValue(base + QStringLiteral("duration"), QByteArray::number(clampedDuration))) {
        return false;
    }
    return writeSysfsValue(base + QStringLiteral("activate"), QByteArrayLiteral("1"));
}

void ChimeEngine::fireNgfdPulse(qreal intensity, int durationMs)
{
    Q_UNUSED(intensity);
    const int clampedDuration = qBound(15, durationMs, 1000);

    QDBusInterface ngf(
        QStringLiteral("com.nokia.NonGraphicFeedback1.Backend"),
        QStringLiteral("/com/nokia/NonGraphicFeedback1"),
        QStringLiteral("com.nokia.NonGraphicFeedback1"),
        QDBusConnection::systemBus()
    );

    if (!ngf.isValid()) {
        qWarning() << "ChimeEngine: ngfd D-Bus interface unavailable";
        return;
    }

    // Map Light / Medium / Strong duration to real droid-vibrator effects in 50-droid-vibrator.ini
    QString effectName = QStringLiteral("strong");
    if (clampedDuration <= 50) {
        effectName = QStringLiteral("short");     // 33 ms
    } else if (clampedDuration >= 120) {
        effectName = QStringLiteral("long");      // 800 ms, stopped at clampedDuration
    }

    QVariantMap props;
    props.insert(QStringLiteral("haptic.effect"), effectName);

    QDBusReply<quint32> reply = ngf.call(QStringLiteral("Play"), QStringLiteral("feedback_alert"), props);
    if (reply.isValid() && effectName == QLatin1String("long")) {
        const quint32 eventId = reply.value();
        QTimer::singleShot(clampedDuration, this, [eventId]() {
            QDBusInterface stopIf(
                QStringLiteral("com.nokia.NonGraphicFeedback1.Backend"),
                QStringLiteral("/com/nokia/NonGraphicFeedback1"),
                QStringLiteral("com.nokia.NonGraphicFeedback1"),
                QDBusConnection::systemBus()
            );
            if (stopIf.isValid()) {
                stopIf.asyncCall(QStringLiteral("Stop"), eventId);
            }
        });
    }
}

void ChimeEngine::triggerVibrationPattern(int pulseCount, int durationMs, int gapMs)
{
    if (pulseCount <= 0) {
        return;
    }
    const int clampedDuration = qBound(15, durationMs, 1000);
    const int clampedGap = qBound(40, gapMs, 600);

    triggerSingleVibration(1.0, clampedDuration);

    for (int i = 1; i < pulseCount; ++i) {
        const int delayMs = i * (clampedDuration + clampedGap);
        QTimer::singleShot(delayMs, this, [this, clampedDuration]() {
            triggerSingleVibration(1.0, clampedDuration);
        });
    }
}

void ChimeEngine::triggerSingleVibration(qreal intensity, int durationMs)
{
    const int clampedDuration = qBound(15, durationMs, 1000);
    if (!fireSysfsPulse(clampedDuration)) {
        fireNgfdPulse(intensity, clampedDuration);
    }
}

void ChimeEngine::triggerDoubleVibration(qreal intensity, int durationMs, int gapMs)
{
    const int clampedDuration = qBound(15, durationMs, 1000);
    const int clampedGap = qBound(40, gapMs, 600);

    triggerSingleVibration(intensity, clampedDuration);

    QTimer::singleShot(clampedDuration + clampedGap, this, [this, intensity, clampedDuration]() {
        triggerSingleVibration(intensity, clampedDuration);
    });
}

void ChimeEngine::sendTransientBannerDbus(const QString &summary, const QString &body)
{
    // Matches Sailfish Lipstick's compact single-line "showBanner" status alert
    // (identical to "Charging" / "MTP"): transient=true, previewSummary ONLY,
    // no previewBody, no remoteActions, maxContentLines=1.
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("Notify")
    );

    QVariantMap hints;
    hints.insert(QStringLiteral("transient"), true);
    hints.insert(QStringLiteral("x-nemo-preview-summary"), summary);
    if (!body.isEmpty()) {
        hints.insert(QStringLiteral("x-nemo-preview-body"), body);
    }
    hints.insert(QStringLiteral("x-nemo-max-content-lines"), 1);
    hints.insert(QStringLiteral("x-nemo-feedback"), QString());
    hints.insert(QStringLiteral("urgency"), QVariant::fromValue<uchar>(1));
    hints.insert(QStringLiteral("category"), QStringLiteral("x-nemo.general"));

    QList<QVariant> args;
    args << QStringLiteral("Chime")          // app_name
         << static_cast<quint32>(0)          // replaces_id
         << QStringLiteral("harbour-chime")  // app_icon
         << QString()                        // summary (empty + transient keeps Events View clean)
         << QString()                        // body
         << QStringList()                    // actions (empty => compact single-line banner)
         << hints                            // hints
         << 2500;                            // expire_timeout (ms)

    msg.setArguments(args);
    QDBusConnection::sessionBus().asyncCall(msg);
}

void ChimeEngine::runHeadlessChime(bool isTest)
{
    if (!m_settings) {
        emit headlessFinished();
        return;
    }

    if (shouldSkipForDnd()) {
        qDebug() << "ChimeEngine: skipping chime because Do Not Disturb / Silent profile is active";
        emit headlessFinished();
        return;
    }

    m_headlessMode = true;
    m_audioPending = false;
    m_vibrationPending = false;

    const bool useRinger = m_settings->syncWithRingerVolume();
    const bool ringerMuted = useRinger && isRingerMuted();

    const QString soundPath = m_settings->resolvedSoundPath();
    if (!soundPath.isEmpty() && QFileInfo::exists(soundPath) && !ringerMuted) {
        m_audioPending = true;
        playSound(soundPath);
    }

    if (m_settings->bannerEnabled()) {
        sendTransientBannerDbus(
            m_settings->formatBannerSummary(isTest),
            QString()
        );
    }

    const bool shouldVibrate = m_settings->vibrationEnabled()
            && (!useRinger || shouldVibrateForSystem());

    if (shouldVibrate) {
        m_vibrationPending = true;
        const int pulseCount = m_settings->vibrationPulseCount();
        const int durationMs = m_settings->vibrationDurationMs();
        const int gapMs = m_settings->vibrationGapMs();
        triggerVibrationPattern(pulseCount, durationMs, gapMs);

        const int totalVibMs = (durationMs * pulseCount) + (gapMs * qMax(0, pulseCount - 1)) + 180;
        QTimer::singleShot(totalVibMs, this, [this]() {
            m_vibrationPending = false;
            checkHeadlessDone();
        });
    }

    // Hard safety cap so the systemd oneshot service always exits cleanly
    QTimer::singleShot(8000, this, [this]() {
        m_audioPending = false;
        m_vibrationPending = false;
        checkHeadlessDone();
    });

    if (!m_audioPending && !m_vibrationPending) {
        // Give async D-Bus notification a moment to flush before exit
        QTimer::singleShot(250, this, &ChimeEngine::headlessFinished);
    }
}

void ChimeEngine::checkHeadlessDone()
{
    if (m_headlessMode && !m_audioPending && !m_vibrationPending) {
        m_headlessMode = false;
        QTimer::singleShot(120, this, &ChimeEngine::headlessFinished);
    }
}
