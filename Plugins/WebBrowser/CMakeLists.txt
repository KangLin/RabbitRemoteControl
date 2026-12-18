cmake_minimum_required(VERSION 3.21)

project(WebBrowser LANGUAGES CXX
   DESCRIPTION "Web browser plugin")

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(WebBrowser_QT_COMPONENTS Core Gui Widgets Network WebEngineWidgets WebEngineCore Sql Xml)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS ${WebBrowser_QT_COMPONENTS})
if(Qt${QT_VERSION_MAJOR}_FOUND)
    FOREACH(_COMPONENT ${WebBrowser_QT_COMPONENTS})
        list(APPEND WebBrowser_LIBS Qt${QT_VERSION_MAJOR}::${_COMPONENT})
    ENDFOREACH()
else()
    message(WARNING "Don't found qt libraries")
    set(BUILD_WEB_BROWSER OFF PARENT_SCOPE)
    return()
endif()
find_package(Qt${QT_VERSION_MAJOR}PrintSupport)
if(Qt${QT_VERSION_MAJOR}PrintSupport_FOUND)
    list(APPEND WebBrowser_LIBS Qt${QT_VERSION_MAJOR}::PrintSupport)
    list(APPEND WebBrowser_PRIVATE_DEFINITIONS HAVE_Printer)
endif()
message("Qt components: ${WebBrowser_LIBS}")
list(APPEND WebBrowser_LIBS Plugin)
set(WebBrowser_SOURCE_FILES
    PluginWebBrowser.cpp
    OperateWebBrowser.cpp
    FrmWebBrowser.cpp
    FrmWebView.cpp
    FrmDownload.cpp
    FrmDownloadManager.cpp
    DlgSettingsWebBrowser.cpp
    ParameterWebBrowser.cpp
    FrmPopup.cpp
    PasswordStore.cpp
    CaptureFullPage.cpp
    MultimediaRecord.cpp
    AddressCompleter.cpp
    AutoCompleteLineEdit.cpp
    DatabaseUrl.cpp
    History/FrmHistory.cpp
    History/HistoryDatabase.cpp
    History/HistoryModel.cpp
    Bookmark/BookmarkDatabase.cpp
    Bookmark/FrmBookmark.cpp
    Bookmark/FrmAddBookmark.cpp
    ProtocolManager/ProtocolManager.cpp
    ProtocolManager/SystemProtocolHandler.cpp
    )
set(WebBrowser_HEADER_FILES
    PluginWebBrowser.h
    OperateWebBrowser.h
    FrmWebBrowser.h
    FrmWebView.h
    FrmDownload.h
    FrmDownloadManager.h
    DlgSettingsWebBrowser.h
    ParameterWebBrowser.h
    FrmPopup.h
    PasswordStore.h
    CaptureFullPage.h
    MultimediaRecord.h
    AddressCompleter.h
    AutoCompleteLineEdit.h
    DatabaseUrl.h
    History/FrmHistory.h
    History/HistoryDatabase.h
    History/HistoryModel.h
    Bookmark/BookmarkDatabase.h
    Bookmark/FrmBookmark.h
    Bookmark/FrmAddBookmark.h
    ProtocolManager/ProtocolManager.h
    ProtocolManager/SystemProtocolHandler.h
    )
set(WebBrowser_UI_FILES
    FrmDownload.ui
    DlgSettingsWebBrowser.ui
    History/FrmHistory.ui
    Bookmark/FrmBookmark.ui
    Bookmark/FrmAddBookmark.ui
    Resource/Resource.qrc
    )

list(APPEND WebBrowser_INCLUDE_DIR
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/History>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Bookmark>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/ProtocolManager>)

if(QT_VERSION VERSION_GREATER_EQUAL "6.7.0")
    list(APPEND WebBrowser_SOURCE_FILES
        DlgWebAuth.cpp
        DlgScreenCapture.cpp
        )
    list(APPEND WebBrowser_HEADER_FILES
        DlgWebAuth.h
        DlgScreenCapture.h
        )
    list(APPEND WebBrowser_UI_FILES
        DlgWebAuth.ui
        DlgScreenCapture.ui
        )
endif()

if(QT_VERSION VERSION_GREATER_EQUAL "6.10.0")
    option(WITH_EXTENSION "With Extension" ON)
    if(WITH_EXTENSION)
        list(APPEND WebBrowser_PRIVATE_DEFINITIONS HAVE_EXTENSION)
        list(APPEND WebBrowser_SOURCE_FILES
            Extension/FrmExtensionManager.cpp
            Extension/FrmExtensionStore.cpp
            )
        list(APPEND WebBrowser_HEADER_FILES
            Extension/FrmExtensionManager.h
            Extension/FrmExtensionStore.h
            )
        list(APPEND WebBrowser_UI_FILES
            Extension/FrmExtensionManager.ui
            Extension/FrmExtensionStore.ui
            )
        list(APPEND WebBrowser_INCLUDE_DIR $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Extension>)
    endif()
endif()

option(WITH_QtKEYCHAIN "With qtkeychain" ON)
if(WITH_QtKEYCHAIN)
    find_package(Qt${QT_VERSION_MAJOR}Keychain)
    if(Qt${QT_VERSION_MAJOR}Keychain_FOUND)
        list(APPEND WebBrowser_PRIVATE_DEFINITIONS HAVE_QTKEYCHAIN)
        list(APPEND WebBrowser_LIBS Qt${QT_VERSION_MAJOR}Keychain::Qt${QT_VERSION_MAJOR}Keychain)
        list(APPEND WebBrowser_INCLUDE_DIR $<BUILD_INTERFACE:${QTKEYCHAIN_INCLUDE_DIRS}/qt${QT_VERSION_MAJOR}keychain>)
    endif()
endif()
ADD_PLUGIN_TARGET(NAME Plugin${PROJECT_NAME}
    ISPLUGIN
    SOURCE_FILES ${WebBrowser_SOURCE_FILES} ${WebBrowser_HEADER_FILES} ${WebBrowser_UI_FILES}
    PRIVATE_LIBS ${WebBrowser_LIBS}
    PRIVATE_INCLUDE_DIRS ${WebBrowser_INCLUDE_DIR}
    PRIVATE_DEFINITIONS ${WebBrowser_PRIVATE_DEFINITIONS} PluginWebBrowser_VERSION="${RabbitRemoteControl_VERSION}"
    DEFINITIONS ${WebBrowser_DEFINITIONS}
    PRIVATE_OPTIONS ${WebBrowser_OPTIONS}
    INSTALL_DIR ${PLUGIN_PATH}
    OUTPUT_DIR ${CMAKE_BINARY_DIR}/${PLUGIN_PATH}
    INSTALL_RPATH ${INSTALL_RPATH}
    VERSION ${RabbitRemoteControl_VERSION}
    )
