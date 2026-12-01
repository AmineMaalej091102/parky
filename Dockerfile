FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        pkg-config \
        libgtk-4-dev \
        adwaita-icon-theme \
        hicolor-icon-theme \
        librsvg2-common \
        cppcheck \
        gcovr \
        python3 \
    && rm -rf /var/lib/apt/lists/*

ENV DISPLAY=:0

WORKDIR /app

# Run as an unprivileged user by default (do not run the container as root).
RUN useradd -m -s /bin/bash parky \
    && chown -R parky:parky /app
USER parky

CMD ["/bin/bash"]
