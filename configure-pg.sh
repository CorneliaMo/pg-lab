#!/bin/bash
make distclean
./configure --prefix=$HOME/pg-lab/install --with-ssl=openssl --enable-debug --enable-cassert --enable-depend CFLAGS="-O0 -g3 -ggdb -fno-omit-frame-pointer -std=gnu17"
