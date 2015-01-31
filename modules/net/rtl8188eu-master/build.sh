#!/bin/bash
source ../env_setup
echo $AM1808_KERNEL
make ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabi- KSRC=$AM1808_KERNEL KVER="2.6.33.4" all
