add_executable(amb_demo demo.cpp)
target_link_libraries(amb_demo PRIVATE amb::amb)
target_compile_options(amb_demo PRIVATE /utf-8)
add_test(NAME amb_demo COMMAND amb_demo)

add_executable(amb_event_test event_test.cpp)
target_link_libraries(amb_event_test PRIVATE amb::amb)
target_compile_options(amb_event_test PRIVATE /utf-8)
add_test(NAME amb_event_test COMMAND amb_event_test)

add_executable(amb_types_test types_test.cpp)
target_link_libraries(amb_types_test PRIVATE amb::amb)
target_compile_options(amb_types_test PRIVATE /utf-8)
add_test(NAME amb_types_test COMMAND amb_types_test)

add_executable(amb_emit_test emit_test.cpp)
target_link_libraries(amb_emit_test PRIVATE amb::amb)
target_compile_options(amb_emit_test PRIVATE /utf-8)
add_test(NAME amb_emit_test COMMAND amb_emit_test)
