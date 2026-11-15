add_executable(test_opcode opcode_test.cpp)
target_link_libraries(test_opcode PRIVATE gbcore)

add_executable(test_interupt interupt_test.cpp)
target_link_libraries(test_interupt PRIVATE gbcore)

# Optional: register with ctest so `ctest` runs both
add_test(NAME opcode COMMAND test_opcode)
add_test(NAME interupt COMMAND test_interupt)