%define __provides_exclude_from ^%{_datadir}/%{name}/lib/.*$
%define __requires_exclude ^libonnxruntime.*$

Name:       ru.omgtu.PhotoRora
Summary:    Photo editor with AI offline
Version:    0.1
Release:    1
License:    BSD-3-Clause
URL:        https://auroraos.ru
Source0:    %{name}-%{version}.tar.bz2

Requires:   sailfishsilica-qt5 >= 0.10.9
BuildRequires:  pkgconfig(auroraapp)
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5Concurrent)
BuildRequires:  qt5-qttools-linguist
BuildRequires:  cmake
BuildRequires:  ninja

%description
PhotoRora — offline photo editor with AI background removal and filters.

%{?aurora_application_metadata}

%prep
%autosetup

%build
# Conan-шаги (onnxruntime) временно отключены — вернём, когда настроим профили Conan.
%cmake -GNinja -DCMAKE_SYSTEM_PROCESSOR=%{_arch}
%ninja_build

%install
%ninja_install
%{?aurora_application_install}

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%defattr(644,root,root,-)
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
%{?aurora_application_files}
