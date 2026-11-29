FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        pkg-config \
        libgtk-3-dev \
        adwaita-icon-theme \
        cppcheck \
        python3 \
    && rm -rf /var/lib/apt/lists/*

ENV DISPLAY=:0

WORKDIR /app

CMD ["/bin/bash"]
