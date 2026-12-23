Name:           rdhm-monitor
Version:        0.3.0
Release:        1%{?dist}
Summary:        Remote Disc Health Monitor - Monitor GUI
License:        GPL-3.0-or-later
URL:            https://github.com/Kicer86/RemoteDiskHealthMonitor

Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake >= 3.16
BuildRequires:  gcc-c++ >= 10
BuildRequires:  make
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtdeclarative-devel
BuildRequires:  qt6-qtquickcontrols2-devel
BuildRequires:  avahi-devel

Requires:       qt6-qtbase-gui
Requires:       qt6-qtdeclarative
Requires:       qt6-qtquickcontrols2
Requires:       qt6-qtsvg
Requires:       hicolor-icon-theme
Requires:       avahi-libs

%description
Qt6/QML graphical application that discovers RDHM agents on the local
network via mDNS/ZeroConf and displays disk health status in real time.

%prep
%autosetup

%build
%cmake -DBUILD_AGENT=OFF -DBUILD_MONITOR=ON
%cmake_build --target monitor

%install
%cmake_install

%files
%license LICENSE
%{_bindir}/rdhm-monitor
%{_datadir}/applications/rdhm-monitor.desktop
%{_datadir}/icons/hicolor/scalable/apps/rdhm-monitor.svg
%{_libdir}/libQtZeroConf.so*

%changelog
* Tue Dec 22 2026 Michał Walenciak <michalwalenciak@gmail.com> - 0.3.0-1
- Release version 0.3.0
* Tue Dec 22 2026 Michał Walenciak <michalwalenciak@gmail.com> - 0.2.2-1
- Release version 0.2.2
* Wed Jul 01 2026 Michał Walenciak <michalwalenciak@gmail.com> - 0.2.1-1
- Release version 0.2.1
* Sat Mar 14 2026 Michał Walenciak <michalwalenciak@gmail.com> - 0.2.0-1
- Initial packaging
