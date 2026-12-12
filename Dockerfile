# syntax=docker/dockerfile:1
# Stages: build -> test (runs every suite) -> runtime (small CLI image)

FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
      g++ cmake make python3 nodejs npm ca-certificates \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)"

FROM build AS test
RUN ctest --test-dir build --output-on-failure \
    && (cd python && PYTHONPATH=src python3 -m unittest discover -s tests) \
    && (cd js && npm test)

FROM debian:bookworm-slim AS runtime
RUN apt-get update && apt-get install -y --no-install-recommends libstdc++6 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd -r -u 10001 expseq
COPY --from=build /src/build/expseq /usr/local/bin/expseq
USER expseq
ENTRYPOINT ["expseq"]
CMD ["--help"]
