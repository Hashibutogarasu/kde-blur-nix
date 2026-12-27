add_executable(blurlogic_test
    blurlogic_test.cpp
    ${CMAKE_SOURCE_DIR}/src/blurlogic.cpp
)
target_include_directories(blurlogic_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(blurlogic_test PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME blurlogic_test COMMAND blurlogic_test)

add_executable(shaders_test shaders_test.cpp)
target_compile_definitions(shaders_test PRIVATE SHADER_DIR="${CMAKE_SOURCE_DIR}/src/shaders")
target_link_libraries(shaders_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME shaders_test COMMAND shaders_test)

set(settings_test_SOURCES
    settings_test.cpp
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/blurlogic.cpp
)
kconfig_add_kcfg_files(settings_test_SOURCES ${CMAKE_SOURCE_DIR}/src/blurconfig.kcfgc)
add_executable(settings_test ${settings_test_SOURCES})
target_include_directories(settings_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(settings_test PRIVATE Qt6::Core Qt6::Gui Qt6::Test KF6::ConfigGui)
add_test(NAME settings_test COMMAND settings_test)

add_executable(taskbarappearance_test
    taskbarappearance_test.cpp
    ${CMAKE_SOURCE_DIR}/src/taskbarappearance.cpp
)
target_include_directories(taskbarappearance_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(taskbarappearance_test PRIVATE THEME_DIR="${CMAKE_SOURCE_DIR}/data/desktoptheme")
target_link_libraries(taskbarappearance_test PRIVATE Qt6::Core Qt6::Test KF6::ConfigCore)
add_test(NAME taskbarappearance_test COMMAND taskbarappearance_test)

find_package(Qt6 COMPONENTS Svg REQUIRED)
add_executable(panelbackground_test panelbackground_test.cpp)
target_compile_definitions(panelbackground_test PRIVATE THEME_DIR="${CMAKE_SOURCE_DIR}/data/desktoptheme")
target_link_libraries(panelbackground_test PRIVATE Qt6::Core Qt6::Gui Qt6::Svg Qt6::Test)
add_test(NAME panelbackground_test COMMAND panelbackground_test)

option(BETTERBLUR_INTEGRATION_TESTS "Build the tests that run the effect inside a virtual KWin. They need a DRM render node." OFF)
if(BETTERBLUR_INTEGRATION_TESTS)
    find_program(BETTERBLUR_DBUS_RUN_SESSION dbus-run-session REQUIRED)
    find_program(BETTERBLUR_KWIN_WAYLAND kwin_wayland REQUIRED)
endif()
if(BETTERBLUR_INTEGRATION_TESTS AND TARGET forceblur)
    add_executable(blur_client blur_client.cpp)
    target_link_libraries(blur_client PRIVATE Qt6::Widgets KF6::WindowSystem)

    add_executable(integration_test integration_test.cpp)
    target_compile_definitions(integration_test PRIVATE
        PLUGIN_FILE="$<TARGET_FILE:forceblur>"
        CONFIG_FILE="$<TARGET_FILE:kwin_better_blur_config>"
        CLIENT_FILE="$<TARGET_FILE:blur_client>"
    )
    target_link_libraries(integration_test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
    add_dependencies(integration_test blur_client)
    add_test(NAME integration_test COMMAND ${BETTERBLUR_DBUS_RUN_SESSION} --config-file=${CMAKE_CURRENT_SOURCE_DIR}/session.conf -- $<TARGET_FILE:integration_test>)
    set_tests_properties(integration_test PROPERTIES TIMEOUT 30)
endif()
