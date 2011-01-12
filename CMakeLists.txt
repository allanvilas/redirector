cmake_minimum_required(VERSION 2.8 FATAL_ERROR)
project(redirector)

option(BUILD_PFCTL_KILL_WRAPPER "Build the pfctl_kill_wrapper utility" ON)

add_subdirectory(src)
if(BUILD_PFCTL_KILL_WRAPPER)
    add_subdirectory(pfctl_kill_wrapper)
endif(BUILD_PFCTL_KILL_WRAPPER)
