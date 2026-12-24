TARGET = harbour-chime

CONFIG += sailfishapp c++11
QT += qml quick multimedia dbus

SOURCES += \
    src/main.cpp \
    src/chimesettings.cpp \
    src/chimescheduler.cpp \
    src/chimeengine.cpp

HEADERS += \
    src/chimesettings.h \
    src/chimescheduler.h \
    src/chimeengine.h

# Bundled original cuckoo chime audio
sounds.files = sounds/cuckoo.wav
exists(sounds/cuckoo.ogg) {
    sounds.files += sounds/cuckoo.ogg
}
sounds.path = /usr/share/$${TARGET}/sounds

# Native systemd --user service and default timer
systemd_user.files = \
    systemd/harbour-chime.service \
    systemd/harbour-chime.timer
systemd_user.path = /usr/lib/systemd/user

# Explicit icon installs so RPM packaging always finds all hicolor sizes
icon86.files = icons/86x86/$${TARGET}.png
icon86.path = /usr/share/icons/hicolor/86x86/apps

icon108.files = icons/108x108/$${TARGET}.png
icon108.path = /usr/share/icons/hicolor/108x108/apps

icon128.files = icons/128x128/$${TARGET}.png
icon128.path = /usr/share/icons/hicolor/128x128/apps

icon172.files = icons/172x172/$${TARGET}.png
icon172.path = /usr/share/icons/hicolor/172x172/apps

INSTALLS += sounds systemd_user icon86 icon108 icon128 icon172

OTHER_FILES += \
    qml/harbour-chime.qml \
    qml/components/qmldir \
    qml/components/CallbackKeys.qml \
    qml/components/NavRow.qml \
    qml/cover/CoverPage.qml \
    qml/pages/MainPage.qml \
    qml/pages/SettingsPage.qml \
    qml/pages/SoundPickerPage.qml \
    qml/pages/AboutPage.qml \
    rpm/harbour-chime.spec \
    harbour-chime.desktop \
    systemd/harbour-chime.service \
    systemd/harbour-chime.timer \
    scripts/generate_cuckoo.py \
    scripts/generate_icons.py \
    README.md
