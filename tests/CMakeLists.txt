add_executable(amb_demo demo.cpp)
target_link_libraries(amb_demo PRIVATE amb::amb)
target_compile_options(amb_demo PRIVATE /utf-8)
