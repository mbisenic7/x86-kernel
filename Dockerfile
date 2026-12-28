FROM debian:trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends gcc gcc-multilib binutils nasm make python3 qemu-system-x86 && rm -rf /var/lib/apt/lists/*
WORKDIR /os
COPY src src
COPY tests tests
COPY Makefile .
RUN make test
CMD ["make","serial"]
