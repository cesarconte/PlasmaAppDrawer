add_executable(test_smoke
    test_smoke.cpp
)

target_link_libraries(test_smoke PRIVATE
    Qt6::Core
    Qt6::Test
)

add_test(NAME test_smoke COMMAND test_smoke)

add_executable(test_catalog_logic
    test_catalog_logic.cpp
)
target_link_libraries(test_catalog_logic PRIVATE
    plasmaappdrawercore
    Qt6::Core
    Qt6::Test
)
add_test(NAME test_catalog_logic COMMAND test_catalog_logic)

add_executable(test_appmodel_lifecycle
    test_appmodel_lifecycle.cpp
    ../src/appmodel.h
    ../src/appmodel.cpp
)
target_include_directories(test_appmodel_lifecycle PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_appmodel_lifecycle PRIVATE
    plasmaappdrawercore
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Test
    KF6::CoreAddons
    KF6::ConfigCore
    KF6::KIOCore
    KF6::KIOGui
    KF6::Service
)
add_test(NAME test_appmodel_lifecycle COMMAND test_appmodel_lifecycle)

add_executable(test_action_guard
    test_action_guard.cpp
)
target_link_libraries(test_action_guard PRIVATE
    plasmaappdrawercore
    Qt6::Core
    Qt6::Test
)
add_test(NAME test_action_guard COMMAND test_action_guard)

add_executable(test_system_actions
    test_system_actions.cpp
    ../src/systemactions.h
    ../src/systemactions.cpp
)
target_include_directories(test_system_actions PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_system_actions PRIVATE
    plasmaappdrawercore
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Test
    KF6::KIOGui
    KF6::Service
)
add_test(NAME test_system_actions COMMAND test_system_actions)

add_executable(test_pin_script_logic
    test_pin_script_logic.cpp
)
target_link_libraries(test_pin_script_logic PRIVATE
    plasmaappdrawercore
    Qt6::Core
    Qt6::Qml
    Qt6::Test
)
add_test(NAME test_pin_script_logic COMMAND test_pin_script_logic)

add_executable(test_panel_pin_controller
    test_panel_pin_controller.cpp
    ../src/panelpincontroller.h
    ../src/panelpincontroller.cpp
)
target_include_directories(test_panel_pin_controller PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_panel_pin_controller PRIVATE
    plasmaappdrawercore
    Qt6::Core
    Qt6::DBus
    Qt6::Qml
    Qt6::Test
)
add_test(NAME test_panel_pin_controller COMMAND test_panel_pin_controller)

add_executable(test_runners_model
    test_runners_model.cpp
    ../src/runnersmodel.h
    ../src/runnersmodel.cpp
)
target_include_directories(test_runners_model PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_runners_model PRIVATE
    plasmaappdrawercore
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Test
    KF6::KIOGui
    KF6::Runner
    KF6::Service
)
add_test(NAME test_runners_model COMMAND test_runners_model)

add_executable(test_qml_contracts
    test_qml_contracts.cpp
)
target_compile_definitions(test_qml_contracts PRIVATE
    PLASMAAPPDRAWER_UI_DIR="${CMAKE_SOURCE_DIR}/contents/ui"
)
target_link_libraries(test_qml_contracts PRIVATE
    Qt6::Core
    Qt6::Qml
    Qt6::Test
)
add_test(NAME test_qml_contracts COMMAND test_qml_contracts)
