Name:       harbour-chime
Summary:    Clock-aligned periodic chime for Commodore Callback 8020
Version:    0.1.0
Release:    1
License:    MIT
URL:        https://github.com/callrack/harbour-chime
Source0:    %{name}-%{version}.tar.bz2

BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5Multimedia)
BuildRequires:  pkgconfig(Qt5DBus)
BuildRequires:  desktop-file-utils

Requires:   sailfishsilica-qt5 >= 0.10.9
Requires:   nemo-qml-plugin-notifications-qt5
Requires:   sailfish-components-pickers-qt5
Requires:   qt5-qtmultimedia-plugin-mediaservice-gstmediaplayer

%description
Harbour Chime is a native Sailfish OS 5.3 periodic chime application tailored
for the Commodore Callback 8020 keypad and D-pad hardware.

Features:
- Clock-aligned intervals: 15, 30, 45, or 60 minutes (default 60 min)
- Bundled original two-tone cuckoo chime plus custom audio file picker
- Transient Sailfish banner notifications (Nemo.Notifications) that auto-dismiss
- Native double quick vibration directly via Sailfish ngfd D-Bus
  with Light / Medium / Strong intensity and pulse duration scaling
- Full D-pad and left/middle/right selector navigation respecting F1-F3 system keys
- Native systemd --user timer background scheduling

%prep
%setup -q -n %{name}-%{version}

%build
%qmake5
%make_build

%install
%qmake5_install

desktop-file-install --delete-original \
    --dir %{buildroot}%{_datadir}/applications \
    %{buildroot}%{_datadir}/applications/%{name}.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
%{_userunitdir}/%{name}.service
%{_userunitdir}/%{name}.timer

%changelog
* Wed Dec 23 2026 Harbour Chime Contributors <dev@callrack.org> - 0.1.0-1
- Initial Sailfish OS 5.3 release for Commodore Callback 8020
