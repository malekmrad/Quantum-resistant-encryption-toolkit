cmake_minimum_required(VERSION 3.10)

# Test executables
add_executable(test_kem test_kem.c)
target_link_libraries(test_kem pqc_static m pthread)

add_executable(test_sig test_sig.c)
target_link_libraries(test_sig pqc_static m pthread)

add_executable(test_secure_crypto test_secure_crypto.c)
target_link_libraries(test_secure_crypto pqc_static m pthread)

add_executable(test_security_validation test_security_validation.c)
target_link_libraries(test_security_validation pqc_static m pthread)

# Run tests
add_test(NAME test_kem COMMAND test_kem)
add_test(NAME test_sig COMMAND test_sig)
add_test(NAME test_secure_crypto COMMAND test_secure_crypto)
add_test(NAME test_security_validation COMMAND test_security_validation)

# Install tests
install(TARGETS test_kem test_sig test_secure_crypto test_security_validation
    RUNTIME DESTINATION bin
)
