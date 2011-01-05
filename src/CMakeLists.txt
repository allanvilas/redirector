include(CheckFunctionExists)
include(CheckIncludeFile)
include(CheckLibraryExists)

if(CMAKE_COMPILER_IS_GNUCXX)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -ggdb")
endif(CMAKE_COMPILER_IS_GNUCXX)

set(Boost_USE_STATIC_LIBS ON)
find_package(Boost 1.42.0 COMPONENTS system thread REQUIRED)

CHECK_INCLUDE_FILE(getopt.h HAVE_GETOPT_H)
CHECK_FUNCTION_EXISTS(getopt HAVE_GETOPT)
if(NOT HAVE_GETOPT)
    message(FATAL_ERROR "This platform does not support getopt")
endif(NOT HAVE_GETOPT)

CHECK_LIBRARY_EXISTS(pthread pthread_create "" LIBPTHREAD_EXISTS)
if(LIBPTHREAD_EXISTS)
    set(ADDITIONAL_LIBRARIES ${ADDITIONAL_LIBRARIES} pthread)
endif(LIBPTHREAD_EXISTS)

find_package(PkgConfig)
pkg_check_modules(Confuse libconfuse)

include_directories(${Boost_INCLUDE_DIRS}
                    ${Confuse_INCLUDE_DIRS}
                    ${PROJECT_SOURCE_DIR}/src
                    ${PROJECT_BINARY_DIR}/src)

link_directories(/usr/lib
                 /usr/local/lib
                 ${Boost_LIBRARY_DIRS}
                 ${Confuse_LIBRARY_DIRS})

set(CPACK_PACKAGE_VERSION_MAJOR "1")
set(CPACK_PACKAGE_VERSION_MINOR "0")
set(CPACK_PACKAGE_VERSION_PATCH "0")
set(CPACK_SOURCE_GENERATOR "TGZ")
set(CPACK_SOURCE_PACKAGE_FILE_NAME "${PROJECT_NAME}-${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}")
include(CPack)

set(REDIRECTOR_VERSION_STRING "${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}")
option(INTERFACE_USING_LOCAL_SOCKET "Use a local (Unix) socket instead of a TCP socket for the interface connection" ON)

if(${CMAKE_INSTALL_PREFIX} STREQUAL "/usr" OR ${CMAKE_INSTALL_PREFIX} STREQUAL "/usr/local")
    set(LOCALSTATEDIR "/var" CACHE PATH "Volatile system information directory")
endif(${CMAKE_INSTALL_PREFIX} STREQUAL "/usr" OR ${CMAKE_INSTALL_PREFIX} STREQUAL "/usr/local")

if(${CMAKE_INSTALL_PREFIX} STREQUAL "/usr")
    set(SYSCONFDIR "/etc" CACHE PATH "System configuration directory")
endif(${CMAKE_INSTALL_PREFIX} STREQUAL "/usr")

set(LOCALSTATEDIR "${CMAKE_INSTALL_PREFIX}/var" CACHE PATH "Volatile system information directory")
set(SYSCONFDIR "${CMAKE_INSTALL_PREFIX}/etc" CACHE PATH "System configuration directory")

mark_as_advanced(LOCALSTATEDIR SYSCONFDIR)

configure_file(config.hpp.in ${PROJECT_BINARY_DIR}/src/config.hpp)

set(redirector_SOURCES
    access_logger.cpp
    block_page_manager.cpp
    config_manager.cpp
    config_reader.cpp
    confuse_wrappers.hpp
    content_rule.cpp
    content_ruleset.cpp
    groups_manager.cpp
    interface_categories.cpp
    interface_client.cpp
    logger.cpp
    main.cpp
    subnet.cpp
    subnet_lockdown_manager.cpp
    traffic_quota_manager.cpp
    utip_client.cpp)

set(redirector_HEADERS
    conditions/group_content_rule_condition.hpp
    conditions/ip_content_rule_condition.hpp
    conditions/range_content_rule_condition.hpp
    conditions/subnet_content_rule_condition.hpp
    conditions/user_content_rule_condition.hpp
    access_logger.hpp
    block_page_manager.hpp
    config.hpp
    config_manager.hpp
    config_reader.hpp
    content_rule.hpp
    content_rule_condition.hpp
    content_ruleset.hpp
    groups_manager.hpp
    interface_categories.hpp
    interface_client.hpp
    logger.hpp
    processed_access.hpp
    subnet.hpp
    subnet_lockdown_manager.hpp
    tokenizer.hpp
    traffic_quota_manager.hpp
    utip_client.hpp)

add_executable(redirector ${redirector_SOURCES} ${redirector_HEADERS})
target_link_libraries(redirector ${Boost_LIBRARIES} ${Confuse_LIBRARIES} ${ADDITIONAL_LIBRARIES})

install(TARGETS redirector DESTINATION bin)
