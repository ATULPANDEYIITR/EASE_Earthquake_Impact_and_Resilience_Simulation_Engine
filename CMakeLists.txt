cmake_minimum_required(VERSION 3.20)

project(EASE VERSION 1.0.0 DESCRIPTION "Earthquake impact and resilience scenario simulator" LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_EXTENSIONS OFF)
option(EASE_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(EASE_ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    else()
        message(FATAL_ERROR "EASE_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
endif()

add_library(ease_core
    src/scenario.cpp
    src/simulation.cpp
    src/sensitivity.cpp
)
target_include_directories(ease_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(ease_core PUBLIC cxx_std_17)

add_executable(ease main.cpp)
target_link_libraries(ease PRIVATE ease_core)

if(MSVC)
    target_compile_options(ease_core PRIVATE /W4 /permissive-)
    target_compile_options(ease PRIVATE /W4 /permissive-)
else()
    target_compile_options(ease_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(ease PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_executable(ease_unit_tests tests/test_simulation.cpp)
    target_link_libraries(ease_unit_tests PRIVATE ease_core)
    if(MSVC)
        target_compile_options(ease_unit_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ease_unit_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME unit COMMAND ease_unit_tests)

    add_executable(ease_sensitivity_tests tests/test_sensitivity.cpp)
    target_link_libraries(ease_sensitivity_tests PRIVATE ease_core)
    if(MSVC)
        target_compile_options(ease_sensitivity_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ease_sensitivity_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME sensitivity COMMAND ease_sensitivity_tests)

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(
            NAME cli_integration
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.py $<TARGET_FILE:ease>
        )
    else()
        message(STATUS "Python 3 not found; CLI integration test will be skipped")
    endif()
endif()

include(GNUInstallDirs)
install(TARGETS ease RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES README.md CHANGELOG.md SECURITY.md
        DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(FILES docs/SENSITIVITY_ANALYSIS.md
        DESTINATION ${CMAKE_INSTALL_DOCDIR})

set(CPACK_PACKAGE_NAME "EASE")
set(CPACK_PACKAGE_VENDOR "ATULPANDEYIITR")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Earthquake impact and resilience scenario screening engine")
set(CPACK_GENERATOR "ZIP;TGZ")
include(CPack)
