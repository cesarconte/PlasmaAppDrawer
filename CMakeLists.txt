cmake_minimum_required(VERSION 3.16)
project(PlasmaAppDrawerModels VERSION 0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src /usr/include/KF6)

find_package(ECM 6.0.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Gui Qml Quick DBus)
find_package(KF6 6.0 REQUIRED COMPONENTS CoreAddons I18n Config KIO Service)
find_package(KF6Runner 6.0 REQUIRED)

qt_add_qml_module(plasmaappdrawermodels
    URI org.cesar.plasmaappdrawer
    VERSION 1.0
    PLUGIN_TARGET plasmaappdrawermodelsplugin
    SOURCES
        src/appmodel.h src/appmodel.cpp
        src/runnersmodel.h src/runnersmodel.cpp
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/org/cesar/plasmaappdrawer
)

target_include_directories(plasmaappdrawermodelsplugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src /usr/include/KF6)
target_include_directories(plasmaappdrawermodels PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src /usr/include/KF6)
target_link_libraries(plasmaappdrawermodelsplugin PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::DBus
    KF6::CoreAddons KF6::I18n KF6::ConfigCore KF6::KIOCore KF6::KIOGui KF6::Service KF6::Runner)
target_link_libraries(plasmaappdrawermodels PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::DBus
    KF6::CoreAddons KF6::I18n KF6::ConfigCore KF6::KIOCore KF6::KIOGui KF6::Service KF6::Runner)

install(TARGETS plasmaappdrawermodelsplugin DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/qml/org/cesar/plasmaappdrawer)
install(FILES ${CMAKE_BINARY_DIR}/org/cesar/plasmaappdrawer/qmldir DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/qml/org/cesar/plasmaappdrawer)
install(FILES ${CMAKE_BINARY_DIR}/org/cesar/plasmaappdrawer/plasmaappdrawermodels.qmltypes DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/qml/org/cesar/plasmaappdrawer OPTIONAL)
install(DIRECTORY contents/ DESTINATION ${CMAKE_INSTALL_DATADIR}/plasma/plasmoids/PlasmaAppDrawer/contents)
install(FILES metadata.json DESTINATION ${CMAKE_INSTALL_DATADIR}/plasma/plasmoids/PlasmaAppDrawer)
