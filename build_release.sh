#!/bin/sh

DIR=release_files/squish_linux/

if [ -e $DIR ] 
then
	rm -rf $DIR
fi
mkdir -p $DIR

make release -j$(nproc)

cp -r assets/ $DIR
cp squish $DIR
