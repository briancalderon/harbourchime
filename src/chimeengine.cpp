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
    , m_headlessMode(false)
    , m_audioPending(false)
    , m_vibrationPending(false)
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    m_player->setAudioRole(QAudio::NotificationRole);
#endif
    m_player->setVolume(100);

    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia || status == QMediaPlayer::InvalidMedia) {
            if (status == QMediaPlayer::InvalidMedia && !m_currentAudioPath.isEmpty()) {
                playWithPaplayFallback(m_currentAudioPath);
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
                playWithPaplayFallback(m_currentAudioPath);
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

    m_currentAudioPath = path;
    m_player->stop();
    m_player->setMedia(QUrl::fromLocalFile(path));
    m_player->play();
}

void ChimeEngine::stopSound()
{
    if (m_player) {
        m_player->stop();
    }
}

void ChimeEngine::playWithPaplayFallback(const QString &filePath)
{
    if (!QFileInfo::exists(filePath)) {
        return;
    }
    QProcess::startDetached(
        QStringLiteral("paplay"),
        { QStringLiteral("--property=media.role=event"), filePath }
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

    m_headlessMode = true;
    m_audioPending = false;
    m_vibrationPending = false;

    const QString soundPath = m_settings->resolvedSoundPath();
    if (!soundPath.isEmpty() && QFileInfo::exists(soundPath)) {
        m_audioPending = true;
        playSound(soundPath);
    }

    if (m_settings->bannerEnabled()) {
        sendTransientBannerDbus(
            m_settings->formatBannerSummary(isTest),
            QString()
        );
    }

    if (m_settings->vibrationEnabled()) {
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
