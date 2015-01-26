#!/bin/bash
source ./env_setup
cd rtl8188C*
cp *.ko ../bin
make
cd ..
