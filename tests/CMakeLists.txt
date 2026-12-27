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
