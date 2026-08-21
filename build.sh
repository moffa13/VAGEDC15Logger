#!/bin/sh

cmake -S . -B build -DCMAKE_CXX_COMPILER=g++-14
cmake --build build
