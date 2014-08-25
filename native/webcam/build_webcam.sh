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
echo $project
source ../../kernel/env_setup
PATH=${AM1808_COMPILER}:$PATH
 arm-none-linux-gnueabi-gcc -shared -o libev3video.so EV3VideoImp.c -fpic -I/usr/lib/jvm/java-7-openjdk-i386/include -std=c99 -Wall  
cp *.so ../bin
