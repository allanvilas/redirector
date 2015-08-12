# 
# ** Remember to change anything in the format of <SOME TEXT> to whatever should go there. 
# ** You'll have to look to find the right directories and binaries.
# 
SET(CMAKE_SYSTEM_NAME Linux)
SET(CMAKE_SYSTEM_VERSION 1)
SET(COMPILE_NETPROTECTION ON)
SET(USER_LIMIT OFF)

#compiler
# toolchain-mips_gcc-4.5-linaro_uClibc-0.9.32
# target-mips_uClibc-0.9.32
SET(CMAKE_C_COMPILER /home/netfilter/openwrt-nprovein/openwrt-realtek/staging_dir/toolchain-mips_rlx4181_gcc-4.5-linaro_uClibc-0.9.33.2/bin/mips-openwrt-linux-gcc)
SET(CMAKE_CXX_COMPILER /home/netfilter/openwrt-nprovein/openwrt-realtek/staging_dir/toolchain-mips_rlx4181_gcc-4.5-linaro_uClibc-0.9.33.2/bin/mips-openwrt-linux-g++)
SET(PKG_CONFIG_EXECUTABLE /home/netfilter/openwrt-nprovein/openwrt-realtek/staging_dir/host/bin/pkg-config) 
SET(PROTOC_EXECUTABLE /home/netfilter/openwrt-nprovein/openwrt-realtek/staging_dir/host/bin/protoc)

#SET(CMAKE_C_FLAGS "-ffreestanding -fno-exceptions -fno-stack-protector")
#SET(CMAKE_CXX_FLAGS "-DBOOST_NO_EXCEPTIONS -ffreestanding -fno-exceptions -fno-stack-protector")
SET(CMAKE_C_FLAGS "-Os")
SET(CMAKE_CXX_FLAGS "-Os -DLOCAL_WHITE_BLACKLISTS -DARPDATABASE -DLOG_MILISECONDS")

SET(CMAKE_FIND_ROOT_PATH /home/netfilter/openwrt-nprovein/openwrt-realtek/staging_dir/target-mips_rlx4181_uClibc-0.9.33.2_lexra/ /home/netfilter/openwrt-nprovein/trunk/staging_dir/toolchain-mips_rlx4181_gcc-4.5-linaro_uClibc-0.9.33.2/)
# for libraries and headers in the target directories
SET(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
SET(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

option(BUILD_PFCTL_KILL_WRAPPER "Build the pfctl_kill_wrapper utility" OFF)
