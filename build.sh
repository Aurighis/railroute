#!/bin/bash
if [[ -z $1 ]]; then
    set -- "build"
fi

if [[ $1 == "configure" ]]; then
    cmake -S . -B build
elif [[ $1 == "run" ]]; then
    if cmake --build build -j $(nproc); then
        env $(grep -v '^#' .env | xargs) ./build/SDLstuff
    fi
elif [[ $1 == "configurerelease" ]]; then
    cmake -DCMAKE_BUILD_TYPE=Release -S . -B build
elif [[ $1 == "build" ]]; then
    cmake --build build -j $(nproc)
fi
