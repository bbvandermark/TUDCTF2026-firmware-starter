FROM espressif/idf:v6.0.1

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        ca-certificates \
        curl \
        ghdl \
        gtkwave \
        iverilog \
        libelf1 \
        libfontconfig1 \
        libfreetype6 \
        libglib2.0-0 \
        libice6 \
        libncurses6 \
        libsm6 \
        libusb-1.0-0 \
        libx11-6 \
        libxext6 \
        libxrender1 \
        libxt6 \
        libxtst6 \
        sudo \
        universal-ctags \
        verilator \
        yosys \
    && rm -rf /var/lib/apt/lists/*

RUN printf '\n. /opt/esp/idf/export.sh\n' >> /home/ubuntu/.bashrc

RUN usermod -aG dialout ubuntu

ARG SERIAL_PORT_GID=986
RUN if getent group "$SERIAL_PORT_GID" >/dev/null; then \
        serial_group="$(getent group "$SERIAL_PORT_GID" | cut -d: -f1)"; \
    else \
        groupadd -g "$SERIAL_PORT_GID" badge_serial; \
        serial_group=badge_serial; \
    fi \
    && usermod -aG "$serial_group" ubuntu

RUN mkdir -p /opt/fpga \
    && chown ubuntu:ubuntu /opt/fpga \
    && printf 'ubuntu ALL=(root) NOPASSWD: /usr/bin/chown\n' > /etc/sudoers.d/fpga-tools \
    && chmod 0440 /etc/sudoers.d/fpga-tools

ENV QUARTUS_ROOTDIR=/opt/fpga/quartus/quartus
ENV SUPRA_ROOT=/opt/fpga/supra
ENV PATH="${QUARTUS_ROOTDIR}/bin:${SUPRA_ROOT}/bin:${SUPRA_ROOT}/Bin:${PATH}"

ENV HOME=/home/ubuntu
USER ubuntu
