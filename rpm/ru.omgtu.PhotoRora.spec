%define __provides_exclude_from ^%{_datadir}/%{name}/lib/.*$
# Все библиотеки, которые мы привозим с собой в share/<имя>/lib (см. conan-deploy-libraries),
# исключаем из автоматических Requires — иначе валидатор пакета их забракует
%define __requires_exclude ^(libonnxruntime.*|libonnx.*|libprotobuf.*|libabsl.*|libXNNPACK.*|libcpuinfo.*|libpthreadpool.*|libflatbuffers.*|libre2.*|libnsync.*|libdate-tz.*|libcrypto.*|libssl.*|libcurl.*|libz\.so.*...|libcurl.*|libz\.so.*|libatomic\.so.*)$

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
BuildRequires:  conan

%description
PhotoRora — offline photo editor with AI background removal and filters.

%{?aurora_application_metadata}

%prep
%autosetup

%build
CONAN_LIB_DIR="%{_builddir}/conan-libs/"
%{set_build_flags}
rm -f "$CONAN_LIB_DIR/conanrun.sh"
# pthreadpool/cci.20231129 собран вручную в кэш движка (обход бага трансляции
# путей mb2 при сборке conan-пакетов из исходников на Windows-хосте):
#   sfdk engine exec -- sb2 -t <target> bash -lc "cd <проект> && \
#       conan-with-aurora-profile install . --output-folder=/tmp/x --build='pthreadpool/*'"
conan-install-if-modified --source-folder="%{_sourcedir}/.." \
    --output-folder="$CONAN_LIB_DIR" -vwarning
PKG_CONFIG_PATH="$CONAN_LIB_DIR":$PKG_CONFIG_PATH
export PKG_CONFIG_PATH
%cmake -GNinja -DCMAKE_SYSTEM_PROCESSOR=%{_arch}
%ninja_build

%install
%ninja_install
EXECUTABLE="%{buildroot}/%{_bindir}/%{name}"
CONAN_LIB_DIR="%{_builddir}/conan-libs/"
SHARED_LIBRARIES="%{buildroot}/%{_datadir}/%{name}/lib"
mkdir -p "$SHARED_LIBRARIES"
conan-deploy-libraries "$EXECUTABLE" "$CONAN_LIB_DIR" "$SHARED_LIBRARIES"
%{?aurora_application_install}

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%defattr(644,root,root,-)
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
%{?aurora_application_files}
