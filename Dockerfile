# Multi-stage build for Snake Game Server
FROM debian:bookworm-slim AS builder

# SSL 인증서(ca-certificates) 추가 설치하여 curl의 HTTPS 통신 문제를 해결합니다.
RUN apt-get update && \
    apt-get install -y --no-install-recommends \
    g++ \
    make \
    cmake \
    libboost-system-dev \
    libboost-thread-dev \
    ca-certificates \
    curl && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy nlohmann/json (Single header version)
RUN mkdir -p include/nlohmann && \
    curl -L https://github.com/nlohmann/json/releases/download/v3.11.2/json.hpp -o include/nlohmann/json.hpp

# Copy project files
COPY server/ .

# Build the project
RUN mkdir build && cd build && \
    cmake .. && \
    make

# Final Runtime Image
FROM debian:bookworm-slim

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
    libboost-system1.81.0 \
    libboost-thread1.81.0 \
    libboost-atomic1.81.0 \
    libboost-chrono1.81.0 && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /root/
COPY --from=builder /app/build/snake_server .

EXPOSE 8080

CMD ["./snake_server"]
