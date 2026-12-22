add_executable(test_theory test_theory.cpp)
target_link_libraries(test_theory PRIVATE kookcore)
add_test(NAME theory COMMAND test_theory)
