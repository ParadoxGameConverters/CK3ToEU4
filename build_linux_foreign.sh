#!/bin/bash

cd imageMagick &&
cat im7.1.1-47.tar.* > im7.1.1-47-linux-source.tar &&
tar xvf im7.1.1-47-linux-source.tar &&
cd ImageMagick-7.1.1-47 &&
./configure --with-quantum-depth=8 --enable-hdri=no --with-x=no --with-utilities=no &&
sudo make install &&
sudo ldconfig /usr/local/lib &&
cd ../../ &&

cmake -H. -Bbuild &&
cmake --build build -- -j5
