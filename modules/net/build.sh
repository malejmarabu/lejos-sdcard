#!/bin/bash
source ./env_setup
cd rtl8188C*
make
cp *.ko ../bin
cd ../rtl8188eu-master*
make ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabi- KSRC=$AM1808_KERNEL KVER="2.6.33.4" all
cp *.ko ../bin
cd ..

