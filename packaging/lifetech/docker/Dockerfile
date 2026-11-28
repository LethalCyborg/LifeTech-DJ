# Build environment for LifeTech DJ on Linux (Ubuntu 24.04), same packages as Mixxx's own CI.
FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive TZ=Etc/UTC
RUN ln -fs /usr/share/zoneinfo/Etc/UTC /etc/localtime && echo Etc/UTC > /etc/timezone
RUN apt-get update && apt-get install -y --no-install-recommends tzdata sudo lsb-release ca-certificates git cmake ninja-build g++ ccache file && rm -rf /var/lib/apt/lists/*
COPY debian_buildenv.sh /tmp/debian_buildenv.sh
RUN echo 'Defaults env_keep += "DEBIAN_FRONTEND TZ"' > /etc/sudoers.d/env && bash /tmp/debian_buildenv.sh setup < /dev/null && rm -rf /var/lib/apt/lists/*
WORKDIR /src
