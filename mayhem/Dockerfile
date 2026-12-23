# syntax=docker/dockerfile:1.7
#
# Commit image for thcrap: the org C/C++ base plus the two dependencies the parsers need —
# jansson (apt, dev headers + static-linkable lib) and json5pp (header-only, pinned, under
# /opt/toolchains/deps). Built from the repo root:
#   docker build -f mayhem/Dockerfile --build-arg COMMIT=$(git rev-parse HEAD) -t thcrap-commit:test .
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends libjansson-dev \
 && rm -rf /var/lib/apt/lists/*

# json5pp (thpatch's fork, the commit thcrap pins as libs/json5pp): single header, built by nothing.
ARG JSON5PP_COMMIT=c2bba387375001156add475414b1ffffc743b570
ARG JSON5PP_SHA256=610e29f15dacff7b3e5a5c81a3474b8b908f0af004c74a2db4d041836f1e91e1
RUN d=/opt/toolchains/deps/json5pp-c2bba38 && mkdir -p "$d/src" \
 && curl -fsSL -o /tmp/json5pp.tgz https://github.com/thpatch/json5pp/archive/${JSON5PP_COMMIT}.tar.gz \
 && echo "${JSON5PP_SHA256}  /tmp/json5pp.tgz" | sha256sum -c - \
 && tar -xzf /tmp/json5pp.tgz --strip-components=1 -C "$d/src" \
 && rm /tmp/json5pp.tgz && chmod -R a+rX "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
