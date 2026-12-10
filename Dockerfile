FROM ubuntu:24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ \
    libcurl4-openssl-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY backend/ /app/backend/
COPY frontend/ /app/frontend/

RUN g++ -std=c++17 -O2 backend/main.cpp -Ibackend/include -o /app/server -lcurl -lpthread

EXPOSE 8080

CMD ["/app/server"]
