cmake_minimum_required(VERSION 3.16)
project(PlasmaAppDrawerModels VERSION 0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(ECM 6.0.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(FeatureSummary)

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Gui Qml Quick DBus)
qt_policy(SET QTP0001 NEW)
find_package(KF6 6.0 REQUIRED COMPONENTS CoreAddons I18n Config KIO Service)
find_package(KF6Runner 6.0 REQUIRED)

add_library(plasmaappdrawercore STATIC
    src/logging.h src/logging.cpp
    src/cataloglogic.h src/cataloglogic.cpp
    src/actionguard.h src/actionguard.cpp
    src/pinscriptlogic.h src/pinscriptlogic.cpp
)
target_include_directories(plasmaappdrawercore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(plasmaappdrawercore PUBLIC Qt6::Core)
target_compile_options(plasmaappdrawercore PRIVATE -Wall -Wextra)

qt_add_qml_module(plasmaappdrawermodelsplugin
    URI org.cesar.plasmaappdrawer
    VERSION 1.0
    NO_PLUGIN_OPTIONAL
    PLUGIN_TARGET plasmaappdrawermodelsplugin
    SOURCES
        src/appmodel.h src/appmodel.cpp
        src/runnersmodel.h src/runnersmodel.cpp
        src/systemactions.h src/systemactions.cpp
        src/panelpincontroller.h src/panelpincontroller.cpp
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/org/cesar/plasmaappdrawer
)

set_target_properties(plasmaappdrawermodelsplugin PROPERTIES PREFIX "lib")

target_include_directories(plasmaappdrawermodelsplugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(plasmaappdrawermodelsplugin PRIVATE -Wall -Wextra)

target_link_libraries(plasmaappdrawermodelsplugin PRIVATE
    plasmaappdrawercore
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::DBus
    KF6::CoreAddons KF6::I18n KF6::ConfigCore KF6::KIOCore KF6::KIOGui KF6::Service KF6::Runner)

install(TARGETS plasmaappdrawermodelsplugin DESTINATION ${KDE_INSTALL_QMLDIR}/org/cesar/plasmaappdrawer)
install(FILES ${CMAKE_BINARY_DIR}/org/cesar/plasmaappdrawer/qmldir DESTINATION ${KDE_INSTALL_QMLDIR}/org/cesar/plasmaappdrawer)
install(FILES ${CMAKE_BINARY_DIR}/org/cesar/plasmaappdrawer/plasmaappdrawermodelsplugin.qmltypes DESTINATION ${KDE_INSTALL_QMLDIR}/org/cesar/plasmaappdrawer OPTIONAL)
install(DIRECTORY contents/ DESTINATION ${KDE_INSTALL_DATADIR}/plasma/plasmoids/PlasmaAppDrawer/contents)
install(FILES metadata.json DESTINATION ${KDE_INSTALL_DATADIR}/plasma/plasmoids/PlasmaAppDrawer)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
