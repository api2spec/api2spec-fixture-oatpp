FROM gcc:13 AS build

WORKDIR /app
RUN apt-get update && apt-get install -y cmake
COPY CMakeLists.txt main.cpp ./
RUN cmake -B build && cmake --build build

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /app/build/server .
EXPOSE 8080
CMD ["./server"]
