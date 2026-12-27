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
    target_link_libraries(integration_test PRIVATE Qt6::Core Qt6::Gui Qt6::DBus Qt6::Test)
    add_dependencies(integration_test blur_client)
    add_test(NAME integration_test COMMAND ${BETTERBLUR_DBUS_RUN_SESSION} --config-file=${CMAKE_CURRENT_SOURCE_DIR}/session.conf -- $<TARGET_FILE:integration_test>)
    set_tests_properties(integration_test PROPERTIES TIMEOUT 300)
endif()
