#!/bin/bash
# Build the project in linux
# Author: Kang Lin <kl222@126.com>

set -e
#set -x

# 安全的 readlink 函数，兼容各种系统
function safe_readlink() {
    local path="$1"
    if [ -L "$path" ]; then
        if command -v readlink >/dev/null 2>&1; then
            if readlink -f "$path" >/dev/null 2>&1; then
                readlink -f "$path"
            else
                readlink "$path"
            fi
        else
            ls -l "$path" | awk '{print $NF}'
        fi
    elif [ -e "$path" ]; then
        if command -v realpath >/dev/null 2>&1; then
            realpath "$path"
        else
            echo "$(cd "$(dirname "$path")" && pwd)/$(basename "$path")"
        fi
    else
        echo "$path"
    fi
}

# Display detailed usage information
function usage_long() {
    cat << EOF
$(basename $0) - Build script

Usage: $0 [OPTION]...

Options:
  -h, --help            Show this help message
  -v, --verbose[=LEVEL] Set verbose mode (LEVEL: ON, OFF, default: $BUILD_VERBOSE)

Directory options:
  --install=DIR         Set installation directory
  --source=DIR          Set source code directory
  --tools=DIR           Set tools directory
  --build=DIR           Set build directory

Docker options:
  --docker:             Run docket for build
  --docker-image:       The name of docker image
  --docker-platform     The docker image platform

Target options:
  --deb:                Build deb package
  --rpm:                Build rpm package
  --appimage:           Build AppImage
  --macos:              Build macOS
  --termux:             Build termux
  --lint:               Check with lint
  --mingw:              Build with mingw for windows

Other options:
  --qt=VERSION    Install Qt (can specify version)(only --appimage)

Examples:
  $0 --base=1 --qt=$QT_VERSION --install=/opt/local -deb
  $0 --verbose --docker --docker-image=$DISTRO:$DISTRO_VERSION --appimage --qt=$QT_VERSION

Environment variables:
  BUILD_VERBOSE     Set verbose mode (ON/OFF, default: $BUILD_VERBOSE)
  QT_VERSION        Set Qt version (default: $QT_VERSION)
EOF
    echo ""
    show_os_info
    exit 0
}

function parse_with_getopt() {
    # [如何使用 getopt 和 getopts 命令解析命令行选项和参数](https://zhuanlan.zhihu.com/p/673908518)
    # [【Linux】Shell 命令 getopts/getopt 用法详解](https://blog.csdn.net/arpospf/article/details/103381621)
    if command -V getopt >/dev/null; then
        echo "getopt is exits"
        #echo "original parameters=[$@]"
        # -o 或 --options 选项后面是可接受的短选项，如 ab:c:: ，表示可接受的短选项为 -a -b -c ，
        # 其中 -a 选项不接参数，-b 选项后必须接参数，-c 选项的参数为可选的
        # 后面没有冒号表示没有参数。后跟有一个冒号表示有参数。跟两个冒号表示有可选参数。
        # -l 或 --long 选项后面是可接受的长选项，用逗号分开，冒号的意义同短选项。
        # -n 选项后接选项解析错误时提示的脚本名字
        OPTS=help,verbose::,docker::,deb::,rpm::,appimage::,macos::,termux::,mingw::,docker-image:,docker-platform::,qt:,install:,source:,tools:,build:,lint::
        ARGS=`getopt -o h,v:: -l $OPTS -n $(basename $0) -- "$@"`
        if [ $? != 0 ]; then
            echo_error "exec getopt fail: $?"
            exit 1
        fi
        #echo "ARGS=[$ARGS]"
        #将规范化后的命令行参数分配至位置参数（$1,$2,......)
        eval set -- "${ARGS}"
        #echo "formatted parameters=[$@]"

        while [ $1 ]
        do
            #echo "\$1: $1"
            #echo "\$2: $2"
            case $1 in
            --install)
                INSTALL_DIR=$2
                shift 2
                ;;
            --source)
                SOURCE_DIR=$2
                shift 2
                ;;
            --tools)
                TOOLS_DIR=$2
                shift 2
                ;;
            --build)
                BUILD_DIR="$2"
                shift 2
                ;;
            -v|--verbose)
                case $2 in
                    "")
                        BUILD_VERBOSE=ON;;
                    *)
                        BUILD_VERBOSE=$2;;
                esac
                shift 2
                ;;
            --docker)
                case $2 in
                    "")
                        DOCKER=1;;
                    *)
                        DOCKER=$2;;
                esac
                shift 2
                ;;
            --docker-image)
                case $2 in
                    "")
                        ;;
                    *)
                        DOCKER_IMAGE=$2
                        DOCKER=1;;
                esac
                shift 2
                ;;
            --docker-platform)
                case $2 in
                    "")
                        ;;
                    *)
                        DOCKER_PLATFORM=$2
                        DOCKER=1;;
                esac
                shift 2
                ;;
            --deb)
                case $2 in
                    "")
                        DEB=1;;
                    *)
                        DEB=$2;;
                esac
                shift 2
                ;;
            --rpm)
                case $2 in
                    "")
                        RPM=1;;
                    *)
                        RPM=$2;;
                esac
                shift 2
                ;;
            --appimage)
                case $2 in
                    "")
                        APPIMAGE=1;;
                    *)
                        APPIMAGE=$2;;
                esac
                shift 2
                ;;
            --macos)
                case $2 in
                    "")
                        MACOS=1;;
                    *)
                        MACOS=$2;;
                esac
                shift 2
                ;;
            --termux)
                case $2 in
                    "")
                        TERMUX=1;;
                    *)
                        TERMUX=$2;;
                esac
                shift 2
                ;;
            --lint)
                case $2 in
                    "")
                        LINT=1;;
                    *)
                        LINT=$2;;
                esac
                shift 2
                ;;
            --mingw)
                case $2 in
                    "")
                        MINGW=1;;
                    *)
                        MINGW=$2;;
                esac
                shift 2
                ;;
            --qt)
                case $2 in
                    "")
                        ;;
                    *)
                        QT_VERSION=$2;;
                esac
                shift 2
                ;;
            --) # 当解析到“选项和参数“与“non-option parameters“的分隔符时终止
                shift
                break
                ;;
            -h | --help)
                usage_long
                shift
                ;;
            *)
                usage_long
                break
                ;;
            esac
        done
    fi
}

# Parse command line arguments
function parse_command_line() {
    # Use getopt if available, otherwise fall back to getopts
    if command -v getopt >/dev/null 2>&1; then
        parse_with_getopt "$@"
    else
        echo "Install GNU getopt"
        exit 1
    fi
}

# Display current configuration
function show_configuration() {
    if [ "$BUILD_VERBOSE" = "ON" ]; then
        echo "=== Current Configuration ==="
        echo "Directory Configuration:"
        echo "  Install Directory: ${INSTALL_DIR:-Not set (using default)}"
        echo "  Source Directory: ${SOURCE_DIR:-Not set (using default)}"
        echo "  Tools Directory: ${TOOLS_DIR:-Not set (using default)}"
        echo "  Build Directory: ${BUILD_DIR:-Not set (using default)}"
        echo "  Build Depend Directory: ${BUILD_DEPEND_DIR:-Not set (using default)}"
        echo ""
        echo "Use Docker: $DOCKER"
        echo "    Docker image: ${DOCKER_IMAGE:-Not set (using default)}"
        echo ""
        echo "Build target:"
        echo "  DEB Package: $DEB"
        echo "  RPM Package: $RPM"
        echo "  AppImage Package: $APPIMAGE"
        echo "  Lint check: $LINT"
        echo "  Mingw: $MINGW"
        echo ""
        echo "Component Installation:"
        echo "  Qt: $QT_VERSION"
        echo ""
        echo "Other Settings:"
        echo "  Verbose Mode: $BUILD_VERBOSE"
        echo "========================="
        echo ""

        show_os_info

    fi

    echo "RabbitCommon_ROOT: $RabbitCommon_ROOT"
    echo "Repo folder: $REPO_ROOT"
    echo "Old folder: $OLD_CWD"
    echo "Current folder: `pwd`"
    echo "BUILD_LINUX_DIR: $BUILD_LINUX_DIR"
}

function validate_parameters() {
    # Validate boolean parameters
    for var in DEB RPM DOCKER APPIMAGE; do
        local value="${!var}"
        if [ "$value" != "0" ] && [ "$value" != "1" ]; then
            echo_error "Error: Parameter $var must be 0 or 1" >&2
            exit 1
        fi
    done

    # Validate build target in OS
    case "$DOCKER_IMAGE" in
        "")
            ;;
        *ubuntu*|*debian*|kali*|*kylin*|*deepin*|linuxmint*)
            if [ $RPM -eq 1 ]; then
              echo_error "Error: Not recommended build rpm package in $DOCKER_IMAGE"
              exit 1
            fi
            ;;
        fedora*|rhel*|centos*|almalinux*|rocky*)
            if [ $DEB -eq 1 ]; then
              echo_error "Error: Not recommended build deb package in $DOCKER_IMAGE"
              exit 1
            fi
            ;;
        *)
            if [ $RPM -eq 1 ]; then
              echo_error "Error: Not recommended build rpm package in $DOCKER_IMAGE"
              exit 1
            fi
            if [ $DEB -eq 1 ]; then
              echo_error "Error: Not recommended build deb package in $DOCKER_IMAGE"
              exit 1
            fi
        ;;
    esac
}

function build_docker() {
    echo_status "Start docker ${DOCKER_IMAGE} $DOCKER_PLATFORM ......"
    ARCH=`dpkg --print-architecture`
    echo "The host arch: $ARCH"
    if [ -z "$DOCKER_IMAGE" ]; then
        echo_error "DOCKER_IMAGE is empty. please set --docker-image"
        exit 1
    fi
    ## Copy the source code to build directory
    pushd ${REPO_ROOT}
    # Generated source archive
    git archive --format=tar.gz -o RabbitRemoteControl.tar.gz --prefix RabbitRemoteControl/ HEAD
    if [ -d ${BUILD_LINUX_DIR} ]; then
        rm -fr ${BUILD_LINUX_DIR}
    fi
    mkdir -p ${BUILD_LINUX_DIR}
    mv RabbitRemoteControl.tar.gz ${BUILD_LINUX_DIR}/
    chmod a+rw ${BUILD_LINUX_DIR}/RabbitRemoteControl.tar.gz
    popd

    DOCKER_PARA="$DOCKER_PARA -e CI=${CI} -e BUILD_VERBOSE=${BUILD_VERBOSE}"
    if [ -d "$RabbitCommon_ROOT" ]; then
        DOCKER_PARA="$DOCKER_PARA --volume ${RabbitCommon_ROOT}:/home/RabbitCommon -e RabbitCommon_ROOT=/home/RabbitCommon"
    fi
    if [ $DEB -eq 1 ]; then
        if [[ "$DOCKER_IMAGE" =~ (ubuntu|debian|linuxmint) ]]; then
            DOCKER_PARA="$DOCKER_PARA -e DEBIAN_FRONTEND=noninteractive -e TZ=UTC"
        fi
        echo "DOCKER_PLATFORM: $DOCKER_PLATFORM"
        if [ -n "$DOCKER_PLATFORM" ]; then
            DOCKER_PARA="$DOCKER_PARA --platform $DOCKER_PLATFORM"
        fi

        docker run --privileged ${DOCKER_PARA} \
            --volume ${REPO_ROOT}:/home/RabbitRemoteControl \
            --volume ${BUILD_LINUX_DIR}:/home/build \
            --volume ${INSTALL_DIR}:/home/install \
            --volume ${TOOLS_DIR}:/home/tools \
            --interactive --rm ${DOCKER_IMAGE} \
            bash -e -x -c "
            if [ ! \$CI ]; then
                tar -C ~ -xf /home/build/RabbitRemoteControl.tar.gz
                export SOURCE_CODE_DIR=~
            else
                export SOURCE_CODE_DIR=/home
            fi
            \${SOURCE_CODE_DIR}/RabbitRemoteControl/Script/build_linux.sh --deb --install=/home/install --tools=/home/tools --verbose=${BUILD_VERBOSE}
            cp \${SOURCE_CODE_DIR}/rabbitremotecontrol*.deb /home/build/
            "
    fi

    if [ $APPIMAGE -eq 1 ]; then
        #if [[ "$DOCKER_IMAGE" =~ ^(ubuntu|debian|linuxmint) ]]; then
        #    DOCKER_PARA="$DOCKER_PARA -e DEBIAN_FRONTEND=noninteractive -e TZ=UTC"
        #fi
        case "$DISTRO" in
        ubuntu|debian|linuxmint)
            DOCKER_PARA="$DOCKER_PARA -e DEBIAN_FRONTEND=noninteractive -e TZ=UTC"
            ;;
        fedora)
            # Install getopt
            dnf install -y util-linux
            ;;
        esac
        docker run --privileged ${DOCKER_PARA} \
            --volume ${REPO_ROOT}:/home/RabbitRemoteControl \
            --volume ${BUILD_LINUX_DIR}:/home/build \
            --volume ${INSTALL_DIR}:/home/install \
            --volume ${TOOLS_DIR}:/home/tools \
            --interactive --rm ${DOCKER_IMAGE} \
            bash -e -x -c "
            if [ ! \$CI ]; then
                tar -C ~ -xf /home/build/RabbitRemoteControl.tar.gz
                export SOURCE_CODE_DIR=~
            else
                export SOURCE_CODE_DIR=/home
            fi
            \${SOURCE_CODE_DIR}/RabbitRemoteControl/Script/build_linux.sh --appimage --install=/home/install --tools=/home/tools --verbose=${BUILD_VERBOSE}
            # Create install script
            echo \"== Create install script ......\"
            mkdir -p /home/build/install
            pushd /home/build/install
            cp \${SOURCE_CODE_DIR}/RabbitRemoteControl/RabbitRemoteControl_*.AppImage .
            chmod a+rx RabbitRemoteControl_*.AppImage
            cp \${SOURCE_CODE_DIR}/RabbitRemoteControl/build_appimage/AppDir/usr/share/applications/io.github.KangLin.RabbitRemoteControl.desktop .
            cp \${SOURCE_CODE_DIR}/RabbitRemoteControl/build_appimage/AppDir/usr/share/icons/hicolor/scalable/apps/io.github.KangLin.RabbitRemoteControl.svg .
            cp \${RabbitCommon_ROOT}/Script/install_appimage.sh install.sh
            chmod a+rx install.sh
            mkdir -p mime/packages
            pushd mime/packages
            cp \${SOURCE_CODE_DIR}/RabbitRemoteControl/build_appimage/AppDir/usr/share/mime/packages/* .
            popd
            popd
            "
    fi

    if [ $RPM -eq 1 ]; then
        docker run ${DOCKER_PARA} --volume ${BUILD_LINUX_DIR}:/home/build \
            --volume ${INSTALL_DIR}:/home/install \
            --volume ${TOOLS_DIR}:/home/tools \
            --privileged --interactive --rm ${DOCKER_IMAGE} \
            bash -e -x -c "
            mkdir -p ~/rpmbuild/SOURCES/
            cp /home/build/RabbitRemoteControl.tar.gz ~/rpmbuild/SOURCES/
            tar -C ~ -xf /home/build/RabbitRemoteControl.tar.gz
            # Install getopt
            dnf install -y util-linux
            ~/RabbitRemoteControl/Script/build_linux.sh --rpm --install=/home/install --tools=/home/tools --verbose=${BUILD_VERBOSE}
            cp ~/rpmbuild/RPMS/`uname -m`/rabbitremotecontrol*.rpm /home/build/
            "
    fi
    exit 0
}

function build_deb() {
    echo_status "build deb package ......"
    pushd $REPO_ROOT/Script

    ./build_depend.sh --system_update --base \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    install_debian_depend $REPO_ROOT

    if [ "$DISTRO" = "deepin" ]; then
        depend_para=--qtkeychain
        export CMAKE_CONFIG_PARAS="$CMAKE_CONFIG_PARAS -DINSTALL_QTKEYCHAIN=ON"
    fi

    if [ -z "$RabbitCommon_ROOT" ] && [ -d "${SOURCE_DIR}/RabbitCommon" ]; then
        export RabbitCommon_ROOT=${SOURCE_DIR}/RabbitCommon
    fi
    # Disable ci warn
    if [ $CI ]; then
        git config --global --add safe.directory $REPO_ROOT
        git config --global --add safe.directory $RabbitCommon_ROOT
    fi

    ./build_depend.sh ${depend_para} \
        --rabbitcommon --tigervnc --pcapplusplus --qtermwidget --qftpserver --libssh \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    export CMAKE_CONFIG_PARAS="$CMAKE_CONFIG_PARAS -DINSTALL_LIBSSH=ON -DRABBIT_ENABLE_INSTALL_TARGETS=ON -DINSTALL_QTERMWIDGET=ON -DINSTALL_QFtpServer=ON"
    ./build_package_deb.sh --install=${INSTALL_DIR} --verbose=${BUILD_VERBOSE}

    popd
}

function build_appimage() {
    echo_status "build AppImage ......"
    local -a depend_args=()
    pushd $REPO_ROOT/Script
    case "$DISTRO" in
    ubuntu|linuxmint)
        # Base
        depend_packages="cmake ninja-build libssl-dev libcrypt-dev libcmark-dev libpcap-dev libcurl4-openssl-dev"
        case "$DISTRO_VERSION" in
            "22.*")
                # Qt6
                depend_packages="$depend_packages qmake6 qt6-tools-dev qt6-tools-dev-tools qt6-base-dev qt6-base-dev-tools \
                    qt6-qpa-plugins libqt6svg6-dev qt6-l10n-tools qt6-translations-l10n \
                    libqt6sql6-mysql libqt6sql6-odbc libqt6sql6-sqlite libqt6sql6-psql \
                    qt6-scxml-dev qt6-multimedia-dev libqt6serialport6-dev libqt6websockets6-dev \
                    qt6-webengine-dev qt6-webengine-dev-tools qt6-webengine-private-dev \
                    qt6-positioning-dev libqt6webchannel6-dev qt6-wayland-dev"
                depend_packages="$depend_packages libmysqlclient-dev"
                # X11
                depend_packages="$depend_packages libxtst-dev libxcb1-dev libxcb-xtest0-dev libxcb-keysyms1-dev"
                depend_packages="$depend_packages libvncserver-dev qtkeychain-qt6-dev"
                depend_args+=(--package "$depend_packages" --freerdp)
                ;;
            *)
                depend_args+=(--default)
                ;;
        esac
        LIB_PATH="lib"
        depend_args+=(--libssh --qtermwidget --qftpserver) #--freerdp --qtkeychain
        ;;
    debian)
        case "$DISTRO_VERSION" in
            "12")
                depend_packages="cmake ninja-build \
                    qmake6 qt6-tools-dev qt6-tools-dev-tools qt6-base-dev qt6-base-dev-tools \
                    qt6-svg-dev qt6-qpa-plugins qt6-l10n-tools qt6-translations-l10n \
                    libqt6sql6-mysql libqt6sql6-odbc libqt6sql6-sqlite libqt6sql6-psql \
                    qt6-scxml-dev qt6-multimedia-dev qt6-serialport-dev qt6-websockets-dev \
                    qt6-webengine-dev qt6-webengine-dev-tools qt6-webengine-private-dev \
                    qml6-module-qtwebengine qml6-module-qtwebengine-controlsdelegates libqt6webenginequick6 \
                    qt6-positioning-dev qt6-webchannel-dev qt6-speech-dev qt6-wayland-dev \
                    libssl-dev libcrypt-dev libcmark-dev zlib1g-dev libpcap-dev libcurl4-openssl-dev \
                    libxtst-dev libxcb1-dev libxcb-xtest0-dev libxcb-keysyms1-dev \
                    libmariadb-dev libmariadb-dev-compat \
                    libvncserver-dev qtkeychain-qt6-dev"
                depend_args+=(--package "$depend_packages" --freerdp)
                ;;
            *)
                depend_args+=(--default)
                ;;
        esac
        LIB_PATH="lib"
        depend_args+=(--libssh --qtermwidget --qftpserver) #--freerdp --qtkeychain
        ;;
    fedora)
        LIB_PATH="lib64"
        depend_args+=(--default --package-tool=dnf --qftpserver)
        #dnf builddep -y ${REPO_ROOT}/Package/rpm/rabbitremotecontrol.spec
        ;;
    *)
        echo_error "Don't build AppImage in $DISTRO"
        depend_args+=(--default)
        ;;
    esac

    ./build_depend.sh --system_update --base "${depend_args[@]}" \
        --tigervnc --pcapplusplus \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    export BUILD_FREERDP=ON
    export PKG_CONFIG_PATH=${INSTALL_DIR}/${LIB_PATH}/pkgconfig:$PKG_CONFIG_PATH
    export LD_LIBRARY_PATH=${INSTALL_DIR}/${LIB_PATH}:$LD_LIBRARY_PATH
    export CMAKE_PREFIX_PATH=${INSTALL_DIR}:${CMAKE_PREFIX_PATH}

    if [ -z "$RabbitCommon_ROOT" ] && [ -d "${SOURCE_DIR}/RabbitCommon" ]; then
        export RabbitCommon_ROOT=${SOURCE_DIR}/RabbitCommon
    fi
    # Disable ci warn
    if [ $CI ]; then
        git config --global --add safe.directory $REPO_ROOT
        git config --global --add safe.directory $RabbitCommon_ROOT
    fi

    ./build_depend.sh \
        --rabbitcommon \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    ./build_appimage.sh --install=${INSTALL_DIR} \
        --tools=${TOOLS_DIR} \
        --source=${SOURCE_DIR} \
        --verbose=${BUILD_VERBOSE}

    popd
}

function build_rpm() {
    echo_status "build rpm package ......"
    pushd $REPO_ROOT/Script
    #dnf builddep -y ${REPO_ROOT}/Package/rpm/rabbitremotecontrol.spec

    ./build_depend.sh --system_update --base --default --package-tool=dnf \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    if [ -z "$RabbitCommon_ROOT" ] && [ -d "${SOURCE_DIR}/RabbitCommon" ]; then
        export RabbitCommon_ROOT=${SOURCE_DIR}/RabbitCommon
    fi

    # Disable ci warn
    if [ $CI ]; then
        git config --global --add safe.directory $REPO_ROOT
        git config --global --add safe.directory $RabbitCommon_ROOT
    fi

    ./build_depend.sh --package-tool=dnf \
        --rabbitcommon --tigervnc --pcapplusplus --qftpserver \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    ./build_package_rpm.sh \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    popd
}

function build_macos() {
    echo_status "build macos bundle package ......"
    pushd $REPO_ROOT/Script
    ./build_depend.sh --system_update --base --default --macos \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    # Disable ci warn
    if [ $CI ]; then
        git config --global --add safe.directory $REPO_ROOT
        git config --global --add safe.directory $RabbitCommon_ROOT
    fi

    export PKG_CONFIG_PATH=${INSTALL_DIR}/${LIB_PATH}/pkgconfig:$PKG_CONFIG_PATH
    export LD_LIBRARY_PATH=${INSTALL_DIR}/${LIB_PATH}:$LD_LIBRARY_PATH
    export CMAKE_PREFIX_PATH=${INSTALL_DIR}:${CMAKE_PREFIX_PATH}

    ./build_depend.sh --macos \
        --rabbitcommon --tigervnc --qtermwidget --qftpserver \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    if [ -z "$RabbitCommon_ROOT" ] && [ -d "${SOURCE_DIR}/RabbitCommon" ]; then
        export RabbitCommon_ROOT=${SOURCE_DIR}/RabbitCommon
    fi

    ./build_macos.sh --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    popd
}

function build_lint() {
    echo_status "Lint check ......"
    pushd $REPO_ROOT/Script
    case "$DISTRO" in
    ubuntu)
        LIB_PATH="lib"
        depend_para="$depend_para --freerdp --libssh --qtermwidget --qtkeychain --qftpserver"
        ;;
    fedora)
        LIB_PATH="lib64"
        depend_para="$depend_para --package-tool=dnf --qftpserver "
        ;;
    *)
    esac

    ./build_depend.sh --system_update --base --default \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    if [ -z "$RabbitCommon_ROOT" ]; then
        export RabbitCommon_ROOT=${SOURCE_DIR}/RabbitCommon
    fi
    # Disable ci warn
    if [ $CI ]; then
        git config --global --add safe.directory $REPO_ROOT
        git config --global --add safe.directory $RabbitCommon_ROOT
    fi

    export PKG_CONFIG_PATH=${INSTALL_DIR}/${LIB_PATH}/pkgconfig:$PKG_CONFIG_PATH
    export LD_LIBRARY_PATH=${INSTALL_DIR}/${LIB_PATH}:$LD_LIBRARY_PATH
    export CMAKE_PREFIX_PATH=${INSTALL_DIR}:${CMAKE_PREFIX_PATH}

    ./build_depend.sh --system_update --base --default \
        --rabbitcommon --tigervnc --pcapplusplus ${depend_para} \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    ./build_lint_check.sh
    popd
}

function build_termux() {
    pushd $REPO_ROOT/Script
    if is_termux; then
        echo_status "build in termux ......"

        ./build_depend.sh --system_update --base \
            --install=${INSTALL_DIR} \
            --source=${SOURCE_DIR} \
            --tools=${TOOLS_DIR} \
            --verbose=${BUILD_VERBOSE}

        if [ -z "$RabbitCommon_ROOT" ]; then
            export RabbitCommon_ROOT=${SOURCE_DIR}/RabbitCommon
        fi
        # Disable ci warn
        if [ $CI ]; then
            git config --global --add safe.directory $REPO_ROOT
            git config --global --add safe.directory $RabbitCommon_ROOT
        fi

        ./build_depend.sh ${depend_para} \
            --rabbitcommon --pcapplusplus --qftpserver \
            --install=${INSTALL_DIR} \
            --source=${SOURCE_DIR} \
            --tools=${TOOLS_DIR} \
            --verbose=${BUILD_VERBOSE}

        ./build_termux.sh --install=${INSTALL_DIR} \
            --source=${SOURCE_DIR} \
            --tools=${TOOLS_DIR} \
            --verbose=${BUILD_VERBOSE}
    else
        echo_error "There are not termux"
    fi
    popd
}

function build_mingw() {
    echo_status "build windows nsis package with mingw ......"
    pushd $REPO_ROOT/Script
    ./build_depend.sh --system_update --base --default \
        --rabbitcommon --qftpserver \
        --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}

    ./build_mingw.sh --install=${INSTALL_DIR} \
        --source=${SOURCE_DIR} \
        --tools=${TOOLS_DIR} \
        --verbose=${BUILD_VERBOSE}
    popd
}

############## Process ##############

if [ -z "$BUILD_VERBOSE" ]; then
    BUILD_VERBOSE=OFF
fi

source "$(dirname "$(safe_readlink "${BASH_SOURCE[0]}")")/common.sh"

if [ "$OS" = "macOS" ]; then
    MACOS=1
else
    MACOS=0
fi

DOCKER=0
DEB=0
RPM=0
APPIMAGE=0
LINT=0
TERMUX=0
MINGW=0

if [ -z "$QT_VERSION" ]; then
    QT_VERSION=6.10.3
fi

# Parse command line arguments (will override environment variables)
parse_command_line "$@"

## Basic variables
if [ $DOCKER -eq 1 ] && [ -z "$DOCKER_IMAGE" ]; then
    DOCKER_IMAGE=$DISTRO
fi

## Directory variables
CURDIR=$(dirname $(safe_readlink $0))
REPO_ROOT=$(safe_readlink $(dirname $(dirname $(safe_readlink $0))))

if [ -z "$BUILD_LINUX_DIR" ]; then
    if [ -z "$BUILD_DIR" ]; then
        BUILD_LINUX_DIR=${REPO_ROOT}/build_linux
    else
        BUILD_LINUX_DIR=${BUILD_DIR}/build_linux
    fi
fi
if [ -z "$SOURCE_DIR" ]; then
    SOURCE_DIR=${BUILD_LINUX_DIR}/source
fi
if [ -z "$TOOLS_DIR" ]; then
    TOOLS_DIR=${BUILD_LINUX_DIR}/tools
fi
if [ -z "$INSTALL_DIR" ]; then
    INSTALL_DIR=${BUILD_LINUX_DIR}/install
fi
#rm -fr $SOURCE_DIR
mkdir -p $SOURCE_DIR
#rm -fr $TOOLS_DIR
mkdir -p $TOOLS_DIR
#rm -fr $INSTALL_DIR
mkdir -p $INSTALL_DIR

# Validate parameters
validate_parameters

# Display configuration
show_configuration

if [ $DOCKER -eq 1 ]; then
    build_docker
fi
if [ $DEB -eq 1 ]; then
    build_deb
fi
if [ $APPIMAGE -eq 1 ]; then
    build_appimage
fi
if [ $RPM -eq 1 ]; then
    build_rpm
fi
if [ $MACOS -eq 1 ]; then
    build_macos
fi
if [ $LINT -eq 1 ]; then
    build_lint
fi
if [ $TERMUX -eq 1 ]; then
    build_termux
fi
if [ $MINGW -eq 1 ]; then
    build_mingw
fi
