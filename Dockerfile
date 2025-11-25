FROM ubuntu:latest

RUN apt update && apt install -y \
    build-essential \
    cmake \
    gdb \
    git \
    pkg-config

WORKDIR /app