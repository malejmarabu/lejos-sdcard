#! /bin/bash
#******************************************************************************************************************
#     COMPILE Webcam lib
#******************************************************************************************************************
# as normal user on linux pc terminal:

echo
echo -------------------------------------------------------------------------------
echo BUILDING 
echo -------------------------------------------------------------------------------
echo
sleep 1

script=`readlink -f "$0"`
# Absolute path this script is in
project=`dirname "$script"`
source ../../kernel/env_setup
PATH=${AM1808_COMPILER}:$PATH
echo "JAVA_HOME: ${JAVA_HOME}"
javahome=${JAVA_HOME:-/usr/lib/jvm/default-java}

echo "Using ${javahome} for Java"

mkdir build 2> /dev/null
rm -rf build/* 2> /dev/null
cd build

cmake -DCMAKE_TOOLCHAIN_FILE=../lejos-arm-gnueabi.toolchain.cmake -DSOFTFP=ON -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTS=OFF -DBUILD_PERF_TESTS=OFF -DJNI_INCLUDE_DIRS=${javahome}/include -DCMAKE_DISABLE_FIND_PACKAGE_JNI=TRUE -DJNI_FOUND=TRUE ../opencv-3.0.0/
make
# make built files available
cp lib/libopencv_java300.so ../../bin/
cp bin/opencv-300.jar ../../bin/
# copy over required run time libs
cp -a ${AM1808_COMPILER}/../arm-none-linux-gnueabi/libc/usr/lib/libstdc++.so* ../../bin/

