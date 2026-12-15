#!/bin/sh

# Debian / Ubuntu
sudo apt install build-essential libsdl2-dev libsdl2-ttf-dev libmpfr-dev pkg-config

# Compilar
make clean
make
./iprimos
