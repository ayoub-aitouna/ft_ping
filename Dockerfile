FROM debian:bullseye

# Bullseye and its final security updates are hosted on the Debian archive.
RUN printf '%s\n' \
    'deb http://archive.debian.org/debian bullseye main' \
    'deb http://archive.debian.org/debian-security bullseye-security main' \
    > /etc/apt/sources.list \
    && rm -f /etc/apt/sources.list.d/debian.sources \
    && apt-get update \
    && apt-get install -y \
    build-essential ca-certificates curl git inetutils-ftp inetutils-ping \
    libpcap-dev net-tools wget zsh \
    && ping -V | grep -Fx 'ping (GNU inetutils) 2.0' \
    && rm -rf /var/lib/apt/lists/*



# install 42 norm + formatter
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       python3-pip python3-setuptools python3-venv \
    && rm -rf /var/lib/apt/lists/*

ENV PIPX_HOME=/opt/pipx \
    PIPX_BIN_DIR=/usr/local/bin

RUN pip3 install pipx \
    && pipx install norminette \
    && pipx install c-formatter-42

RUN useradd -ms /bin/bash PING

WORKDIR /app
RUN chown -R PING:PING /app
# USER PING
RUN installer="$(curl -fsSL https://raw.githubusercontent.com/ohmyzsh/ohmyzsh/master/tools/install.sh)" \
    && sh -c "$installer" "" --unattended

SHELL ["/usr/bin/zsh", "-c"]

