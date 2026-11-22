Name:       lightsd
Summary:    Notification light daemon
Version:    0.1.0
Release:    1
License:    GPLv2
Source0:    %{name}-%{version}.tar.bz2

BuildRequires: cmake
BuildRequires: pkgconfig(Qt5Core)
BuildRequires: pkgconfig(Qt5DBus)
BuildRequires: pkgconfig(gio-2.0)
BuildRequires: pkgconfig(mlite5)
BuildRequires: systemd

Requires: mce
Requires: sensorfw-qt5
Requires(post): systemd
Requires(postun): systemd

%description
Device-independent daemon for notification lights: shows incoming calls,
notifications and the charging level on whatever lights a device has. The
device side is a JSON description installed by the device adaptation
(/usr/share/lightsd/devices, selected in /etc/lightsd/lightsd.conf).

%package settings
Summary:    Settings page for lightsd
Requires:   %{name} = %{version}-%{release}
Requires:   jolla-settings
Requires:   nemo-qml-plugin-configuration-qt5
Requires:   nemo-qml-plugin-dbus-qt5

%description settings
Settings > Lights: choose which events light up, their effects and the
brightness.

%prep
%setup -q -n %{name}-%{version}

%build
%cmake .
%make_build

%install
%make_install
mkdir -p %{buildroot}%{_prefix}/lib/systemd/user/post-user-session.target.wants
ln -s ../lightsd.service %{buildroot}%{_prefix}/lib/systemd/user/post-user-session.target.wants/
mkdir -p %{buildroot}%{_prefix}/lib/systemd/system/multi-user.target.wants
ln -s ../lightsd-permissions.service %{buildroot}%{_prefix}/lib/systemd/system/multi-user.target.wants/

%post
systemctl daemon-reload || :

%postun
systemctl daemon-reload || :

%files
%license LICENSE
%{_bindir}/lightsd
%{_libexecdir}/lightsd/lightsd-permissions
%{_prefix}/lib/systemd/user/lightsd.service
%{_prefix}/lib/systemd/user/post-user-session.target.wants/lightsd.service
%{_prefix}/lib/systemd/system/lightsd-permissions.service
%{_prefix}/lib/systemd/system/multi-user.target.wants/lightsd-permissions.service
%dir %{_datadir}/lightsd
%dir %{_datadir}/lightsd/devices

%files settings
%{_datadir}/jolla-settings/entries/lights.json
%{_datadir}/jolla-settings/pages/lights
