# Each test file becomes its own executable (plus the shared runner).
function(ecosim_add_test name)
  add_executable(${name} ${name}.cpp test_main.cpp)
  target_link_libraries(${name} PRIVATE ecosim_cli ecosim_core)
  target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  add_test(NAME ${name} COMMAND ${name})
  if(ECOSIM_SANITIZE)
    # Sanitizer builds are ~20x slower, so the long loops in the stress tests
    # run 4x smaller there. Release runs use the full sizes.
    target_compile_definitions(${name} PRIVATE ECOSIM_TEST_DIVISOR=4)
  endif()
endfunction()

ecosim_add_test(test_rng)
ecosim_add_test(test_cli_input)
ecosim_add_test(test_classic_timing)
ecosim_add_test(test_classic_edges)
ecosim_add_test(test_classic_stress)
ecosim_add_test(test_classic_golden)

# Smoke tests of the real executable (the exact exit codes and messages are
# checked in-process by test_cli_input).
add_test(NAME headless_smoke_ok
         COMMAND ecosim_headless --producers 50 --consumers 10 --turns 30 --seed 7)
add_test(NAME headless_smoke_rejects_garbage
         COMMAND ecosim_headless --producers abc)
set_tests_properties(headless_smoke_rejects_garbage PROPERTIES WILL_FAIL TRUE)
