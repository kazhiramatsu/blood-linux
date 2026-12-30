ARG BASE=alpine:3.22
FROM ${BASE} AS generate
ARG MESSAGE=hello
RUN echo "$MESSAGE from Linux" >/message

FROM ${BASE}
COPY --from=generate /message /message
CMD ["/bin/cat", "/message"]
