FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        pkg-config \
        libgtk-3-dev \
        adwaita-icon-theme \
        hicolor-icon-theme \
        librsvg2-common \
        cppcheck \
        python3 \
    && rm -rf /var/lib/apt/lists/* \
    && gtk-update-icon-cache -f /usr/share/icons/Adwaita

ENV DISPLAY=:0

WORKDIR /app

CMD ["/bin/bash"]
