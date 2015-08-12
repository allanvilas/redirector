# 
# ** Remember to change anything in the format of <SOME TEXT> to whatever should go there. 
# ** You'll have to look to find the right directories and binaries.
# 
SET(CMAKE_SYSTEM_NAME Linux)
SET(CMAKE_SYSTEM_VERSION 1)
SET(COMPILE_NETPROTECTION ON)
SET(USER_LIMIT OFF)

# Change these paths before compiling
SET(OPENWRT_DIR /home/netfilter/openwrt-mt7620/openwrt)
SET(OPENWRT_TOOLCHAIN toolchain-mipsel_24kec+dsp_gcc-4.8-linaro_uClibc-0.9.33.2)
SET(OPENWRT_TARGET target-mipsel_24kec+dsp_uClibc-0.9.33.2)

SET(OPENWRT_STAGING ${OPENWRT_DIR}/staging_dir)

# env
SET(ENV{STAGING_DIR} ${OPENWRT_STAGING})
SET(ENV{STAGING_PREFIX} ${OPENWRT_STAGING})
SET(ENV{PKG_CONFIG_PATH} ${OPENWRT_STAGING}/${OPENWRT_TARGET}/usr/lib/pkgconfig/)
SET(ENV{PATH} $ENV{PATH}:${OPENWRT_STAGING}/host/bin/)

# compiler
SET(CMAKE_C_COMPILER ${OPENWRT_STAGING}/${OPENWRT_TOOLCHAIN}/bin/mipsel-openwrt-linux-gcc)
SET(CMAKE_CXX_COMPILER ${OPENWRT_STAGING}/${OPENWRT_TOOLCHAIN}/bin/mipsel-openwrt-linux-g++)
SET(PKG_CONFIG_EXECUTABLE ${OPENWRT_STAGING}/host/bin/pkg-config)
SET(PROTOC_EXECUTABLE ${OPENWRT_STAGING}/host/bin/protoc)

#SET(CMAKE_C_FLAGS "-ffreestanding -fno-exceptions -fno-stack-protector")
#SET(CMAKE_CXX_FLAGS "-DBOOST_NO_EXCEPTIONS -ffreestanding -fno-exceptions -fno-stack-protector")
SET(CMAKE_C_FLAGS "-Os")
SET(CMAKE_CXX_FLAGS "-Os -DLOCAL_WHITE_BLACKLISTS -DARPDATABASE -DLOG_MILISECONDS")

SET(CMAKE_FIND_ROOT_PATH ${OPENWRT_STAGING}/${OPENWRT_TARGET}/ ${OPENWRT_DIR}/${OPENWRT_TOOLCHAIN}/)
# for libraries and headers in the target directories
SET(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
SET(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

option(BUILD_PFCTL_KILL_WRAPPER "Build the pfctl_kill_wrapper utility" OFF)
