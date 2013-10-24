# 
# ** Remember to change anything in the format of <SOME TEXT> to whatever should go there. 
# ** You'll have to look to find the right directories and binaries.
# 
SET(CMAKE_SYSTEM_NAME Linux)
SET(CMAKE_SYSTEM_VERSION 1)

#compiler
# toolchain-mips_34kc_gcc-4.6-linaro_uClibc-0.9.33.2/
SET(CMAKE_C_COMPILER /home/ubuntu/openwrt/trunk/staging_dir/toolchain-mips_34kc_gcc-4.6-linaro_uClibc-0.9.33.2/bin/mips-openwrt-linux-gcc)
SET(CMAKE_CXX_COMPILER /home/ubuntu/openwrt/trunk/staging_dir/toolchain-mips_34kc_gcc-4.6-linaro_uClibc-0.9.33.2/bin/mips-openwrt-linux-g++)
SET(PKG_CONFIG_EXECUTABLE /home/ubuntu/openwrt/trunk/staging_dir/host/bin/pkg-config) 

SET(CMAKE_C_FLAGS "-ffreestanding -fno-exceptions -fno-stack-protector")
SET(CMAKE_CXX_FLAGS "-ffreestanding -fno-exceptions -fno-stack-protector")

SET(CMAKE_FIND_ROOT_PATH /home/ubuntu/openwrt/trunk/staging_dir/target-mips_34kc_uClibc-0.9.33.2/ /home/ubuntu/openwrt/trunk/staging_dir/toolchain-mips_34kc_gcc-4.6-linaro_uClibc-0.9.33.2/)
+option(BUILD_PFCTL_KILL_WRAPPER "Build the pfctl_kill_wrapper utility" OFF)
# for libraries and headers in the target directories
SET(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
SET(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
