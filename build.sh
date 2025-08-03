#!/bin/bash

set -e

echo "Building..."

mkdir -p build
g++ -std=c++17 -Iinclude -Wall -O2 src/*.cpp -o build/crawler
