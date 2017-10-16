include(CheckFunctionExists)
include(CheckIncludeFile)
include(CheckIncludeFileCXX)
include(CheckLibraryExists)

# Compile to different vendors. Only enable one at a time with "cmake -D" option
option(COMPILE_NETPROTECTION ON)
option(COMPILE_BLUEPEX OFF)

option(INTERFACE_USING_LOCAL_SOCKET "Use a local (Unix) socket instead of a TCP socket for the interface connection" OFF)
option(LOG_NO_MATCH_CATEGORIES "Log the categories that don't match an access (not recommended)" OFF)
option(USER_LIMIT "Enable shared memory and user limit" ON)

# Cmake debug / release flag
message("CMAKE_BUILD_TYPE = ${CMAKE_BUILD_TYPE}")
if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(NDEBUG OFF)
    message("[Debug mode]")
else(CMAKE_BUILD_TYPE MATCHES Debug)
    set(NDEBUG ON)
    message("[Release mode]")
endif(CMAKE_BUILD_TYPE MATCHES Debug)


# Compiler flags
if(CMAKE_COMPILER_IS_GNUCXX)
    if(EXISTS /usr/ports AND IS_DIRECTORY /usr/ports)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Os -Wall")
    else(EXISTS /usr/ports AND IS_DIRECTORY /usr/ports)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Os -Wall")
    endif(EXISTS /usr/ports AND IS_DIRECTORY /usr/ports)
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS} -ggdb -O0")
endif(CMAKE_COMPILER_IS_GNUCXX)

# boost
set(Boost_USE_STATIC_LIBS ON)
find_package(Boost 1.42.0 COMPONENTS system thread REQUIRED)

include_directories(${Boost_INCLUDE_DIRS})
CHECK_INCLUDE_FILE_CXX(boost/thread/lock_guard.hpp HAVE_BOOST_THREAD_LOCK_GUARD_HPP)
message(STATUS "Boost")
message(STATUS ${HAVE_BOOST_THREAD_LOCK_GUARD_HPP})

# getopt
CHECK_INCLUDE_FILE(getopt.h HAVE_GETOPT_H)
if (NOT HAVE_GETOPT_H)
  CHECK_INCLUDE_FILE(unistd.h HAVE_GETOPT_H)
endif(NOT HAVE_GETOPT_H)

CHECK_FUNCTION_EXISTS(getopt HAVE_GETOPT)

# pthread
CHECK_LIBRARY_EXISTS(pthread pthread_create "" LIBPTHREAD_EXISTS)
if(LIBPTHREAD_EXISTS)
    set(pthread_LIBRARIES pthread)
endif(LIBPTHREAD_EXISTS)

# libconfuse
find_package(PkgConfig)
pkg_check_modules(Confuse REQUIRED libconfuse)

# protubuf
if(NOT COMPILE_NETPROTECTION)
    pkg_check_modules(Protobuf REQUIRED protobuf)

    find_program(PROTOC_EXECUTABLE NAMES protoc PATHS /usr/bin /usr/local/bin /home/ubuntu/openwrt/trunk/staging_dir/host/bin DOC "Protobuf compiler executable")
    if(NOT PROTOC_EXECUTABLE)
        message(FATAL_ERROR "Failed to locate the protoc compiler")
    endif(NOT PROTOC_EXECUTABLE)
    mark_as_advanced(PROTOC_EXECUTABLE)

    set(PROTOBUF_FILES utip.proto)
    foreach(name ${PROTOBUF_FILES})
        get_filename_component(noext ${name} NAME_WE)
        add_custom_command(
            OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${noext}.pb.cc" "${CMAKE_CURRENT_BINARY_DIR}/${noext}.pb.h"
            DEPENDS ${name}
            COMMAND ${PROTOC_EXECUTABLE} --cpp_out=${CMAKE_CURRENT_BINARY_DIR} ${name}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "Compiling ${name}")
    endforeach(name)
endif(NOT COMPILE_NETPROTECTION)

# libnfi
find_path(NFI_INCLUDE_DIR libnfi/ContentList.h /usr/include /usr/local/include)
find_library(NFI_LIBRARY NAMES nfi)
if(NOT NFI_INCLUDE_DIR OR NOT NFI_LIBRARY)
     message(FATAL_ERROR "Unable to find libnfi")
endif(NOT NFI_INCLUDE_DIR OR NOT NFI_LIBRARY)
set(ADDITIONAL_LIBRARIES ${ADDITIONAL_LIBRARIES} nfi)

# librt used by boost/interprocess
set(ADDITIONAL_LIBRARIES ${ADDITIONAL_LIBRARIES} rt)

# Directories
include_directories(${Boost_INCLUDE_DIRS}
                    ${Confuse_INCLUDE_DIRS}
                    ${NFI_INCLUDE_DIR}
                    ${CMAKE_CURRENT_SOURCE_DIR}
                    ${CMAKE_CURRENT_BINARY_DIR})

link_directories(/usr/lib
                 /usr/local/lib
                 ${Boost_LIBRARY_DIRS}
                 ${Confuse_LIBRARY_DIRS})

if(NOT COMPILE_NETPROTECTION)
    include_directories(${Protobuf_INCLUDE_DIRS})
    link_directories(${LINK_DIRECTORIES} ${Protobuf_LIBRARY_DIRS})
endif(NOT COMPILE_NETPROTECTION)

set(REDIRECTOR_VERSION_STRING "${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}")

if(${CMAKE_INSTALL_PREFIX} STREQUAL "/usr" OR ${CMAKE_INSTALL_PREFIX} STREQUAL "/usr/local")
    set(LOCALSTATEDIR "/var" CACHE PATH "Volatile system information directory")
endif(${CMAKE_INSTALL_PREFIX} STREQUAL "/usr" OR ${CMAKE_INSTALL_PREFIX} STREQUAL "/usr/local")

if(${CMAKE_INSTALL_PREFIX} STREQUAL "/usr")
    set(SYSCONFDIR "/etc" CACHE PATH "System configuration directory")
endif(${CMAKE_INSTALL_PREFIX} STREQUAL "/usr")

set(LOCALSTATEDIR "${CMAKE_INSTALL_PREFIX}/var" CACHE PATH "Volatile system information directory")
set(SYSCONFDIR "${CMAKE_INSTALL_PREFIX}/etc" CACHE PATH "System configuration directory")

mark_as_advanced(LOCALSTATEDIR SYSCONFDIR)

# Sources and Headers
configure_file(config.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/config.hpp)

set(redirector_SOURCES
    access_logger.cpp
    arpDatabase.cpp
    block_page_manager.cpp
    config_manager.cpp
    config_reader.cpp
    confuse_wrappers.hpp
    content_rule.cpp
    content_ruleset.cpp
    file_access_logger.cpp
    groups_manager.cpp
    interface_categories.cpp
    interface_client.cpp
    interface_connector.cpp
    local_white_blacklists.cpp
    logger.cpp
    main.cpp
    quota_manager.cpp
    subnet.cpp
    subnet_lockdown_manager.cpp
    syslog_access_logger.cpp)

set(redirector_HEADERS
    ${CMAKE_CURRENT_BINARY_DIR}/config.hpp
    conditions/group_content_rule_condition.hpp
    conditions/ip_content_rule_condition.hpp
    conditions/range_content_rule_condition.hpp
    conditions/subnet_content_rule_condition.hpp
    conditions/user_content_rule_condition.hpp
    access_logger.hpp
    arpDatabase.hpp
    block_page_manager.hpp
    config.hpp
    config_manager.hpp
    config_reader.hpp
    content_rule.hpp
    content_rule_condition.hpp
    content_ruleset.hpp
    file_access_logger.hpp
    groups_manager.hpp
    interface_categories.hpp
    interface_client.hpp
    interface_connector.hpp
    local_white_blacklists.hpp
    logger.hpp
    processed_access.hpp
    quota_manager.hpp
    stream_connector.hpp
    stream_interface_connector.hpp
    subnet.hpp
    subnet_lockdown_manager.hpp
    syslog_access_logger.hpp
    timestamp.hpp
    tokenizer.hpp match_glob_pattern.cpp)


if(COMPILE_NETPROTECTION)
    message(STATUS "Compiling Redirector [NetProtection]")

    unset(Protobuf_LIBRARIES)

else(COMPILE_NETPROTECTION)
    message(STATUS "Compiling Redirector [Default]")

    set(redirector_SOURCES
        ${redirector_SOURCES}
        ${CMAKE_CURRENT_BINARY_DIR}/utip.pb.cc
        utip_client.cpp)

    set(redirector_HEADERS
        ${redirector_HEADERS}
        ${CMAKE_CURRENT_BINARY_DIR}/utip.pb.h
        utip_client.hpp
        utip_headers.hpp)

endif(COMPILE_NETPROTECTION)


if(USER_LIMIT)
    message(STATUS "Shared memory and user limit are available in this build")
    set(redirector_SOURCES
        ${redirector_SOURCES}
        shared_memory_manager.cpp
        user_limit.cpp)

    set(redirector_HEADERS
        ${redirector_HEADERS}
        shared_memory_manager.hpp
        user_limit.hpp)

endif(USER_LIMIT)


# Target
add_executable(redirector ${redirector_SOURCES} ${redirector_HEADERS})
target_link_libraries(
    redirector
    ${Boost_LIBRARIES}
    ${Confuse_LIBRARIES}
    ${Protobuf_LIBRARIES}
    ${pthread_LIBRARIES}
    ${ADDITIONAL_LIBRARIES} )


add_custom_target(
    pre_redirector
    COMMAND touch ${CMAKE_CURRENT_SOURCE_DIR}/timestamp.hpp
)

add_dependencies(redirector pre_redirector)

install(TARGETS redirector DESTINATION bin)
