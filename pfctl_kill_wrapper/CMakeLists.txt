if(CMAKE_COMPILER_IS_GNUCXX)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -ggdb")
endif(CMAKE_COMPILER_IS_GNUCXX)

add_executable(pfctl_kill_wrapper main.cpp)
install(TARGETS pfctl_kill_wrapper DESTINATION bin)
