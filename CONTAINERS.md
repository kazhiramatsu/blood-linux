# Containers in blood-linux

Run a Linux arm64 image inside a fresh single-CPU Linux machine. The built-in commands need no Docker installation. An optional Unix socket accepts a subset of the Docker Engine API.

## Run an image

The [usual build prerequisites](README.md#usage) apply. GitHub Actions builds the kernel and runs the integration tests. A checkout with the machine already built can run these examples.

```sh
./harness.sh pull alpine:3.22
./harness.sh run --rm --pull never alpine:3.22 /bin/echo ready
./harness.sh run -w /work -e WORD=hello alpine:3.22 sh -c 'echo "$PWD $WORD"'
printf 'one\ntwo\n' | ./harness.sh run -i alpine:3.22 cat
```

Each run gets a private root filesystem. The program runs with the image's entrypoint, arguments, environment, working directory and user. Supply arguments after the image to replace the default command. Use `--entrypoint PATH` to override its entrypoint. Exit status, stdout and stderr travel over AF_VSOCK. The guest can run several processes at a time on its one CPU.

| Option | Effect |
|---|---|
| `--pull always`, `missing` or `never` | Choose when to fetch an image. The default is `missing`. |
| `--platform linux/arm64` | Select the supported architecture. |
| `-i`, `-t` | Forward stdin or request a guest terminal. A terminal combines output streams. |
| `-u USER[:GROUP]`, `-w DIR` | Use numeric IDs or names from the image, and an absolute working directory. |
| `-e KEY=VALUE`, `-e KEY` | Supply a value or explicitly pass an existing host variable. |
| `-m 1g` | Set guest RAM. The default is 256 MiB and increases for larger images. Supported sizes are 128 through 4095 MiB. |
| `-p 127.0.0.1:25432:5432` | Publish a TCP port on the host loopback interface. The shorter form `-p 25432:5432` also binds only to loopback. |
| `--timeout-ms N`, `--max-output BYTES` | Bound a command or its combined output. Zero means unlimited. |
| `--rm` | Accepted for compatibility. Direct runs always discard their machine on exit. |

`./harness.sh exec PROGRAM` starts a fresh machine with the small built-in userspace. For another command on a **running** container use `docker exec` with the socket below.

## Build and transfer images

```sh
./harness.sh docker build --build-arg MESSAGE=welcome -t demo:v1 examples/hello
./harness.sh run demo:v1
./harness.sh tag demo:v1 demo:latest
./harness.sh images
./harness.sh inspect demo:v1
./harness.sh save -o /tmp/demo.tar demo:v1
./harness.sh load -i /tmp/demo.tar
./harness.sh rmi demo:latest
```

The [example](examples/hello/Dockerfile) runs a command in a build stage, then copies its output into a second stage. The command above prints `welcome from Linux`. Pass `--build-arg BASE=...` to select a different local Alpine reference. Each RUN executes inside a guest. The builder computes added, changed and deleted files before publishing the result. Stages within a build can share a verified base tree. A new build executes its RUN steps again.

- Supply a directory with a Dockerfile and optional `.dockerignore`, or `-` for a Dockerfile or tar context on stdin. Use `-f FILE`, `--target STAGE`, `--build-arg KEY=VALUE`, `--pull` and `-t NAME` as needed.
- The subset includes FROM, named stages, scratch, ARG, ENV, WORKDIR, USER, SHELL, RUN, COPY, local ADD, ENTRYPOINT and CMD. COPY supports `--from`, `--chown` and numeric `--chmod`. LABEL, EXPOSE, VOLUME and STOPSIGNAL are image metadata. A VOLUME declaration creates no persistent storage here.
- Unsupported features include remote contexts and ADD sources, BuildKit directives, network package installation in RUN, secrets, cache mounts and reusing RUN results from a previous build. An unsupported instruction fails the build. A failed RUN leaves the previous tag intact.
- Pulls use anonymous HTTPS registry access. Pin a reference with `@sha256:…` for repeatability. The loader accepts Docker save tar files and OCI layouts in tar form. It checks stored blob sizes and digests, uncompressed layer IDs and archive paths. Large images may exceed the 512 MiB archive or expanded layer budget. The loader does not reproduce every Linux file attribute.
- The local store defaults to the ignored `.images/` directory. Set `BLOOD_IMAGE_STORE` to isolate a project. Removing tags and manifests can leave unreferenced blobs on disk. A prepared image can be reused after the archive and source layers have been verified. The host can check these concurrently. Keep the store private. Never check an image, guest archive or snapshot into Git.

### What gets reused

During a Dockerfile build, `RUN` and `COPY --from` can use a single copy of the verified base layers. Each command gets its own file index. Changes from a RUN enter the image as a new layer. Runtime directories and another stage's changes stay out of the base. `COPY --chown` resolves names in the destination stage, even when the source stage has different user and group files.

A single-image import prepares the image files while the verified layer tree is available. A pull can prepare them on first use. The store keeps `prepared-v1/<image-id>.files` and `.json` for that image. The metadata binds the manifest, expanded size, account records and payload digest. The prepared files contain only the image payload. The machine, boot archive, guest helper and running state stay separate.

Each launch verifies the configuration and layer digests, checks the prepared data and passes the checked file descriptor to a fresh machine. A damaged cache is rebuilt from verified layers. A different working directory bypasses the cache. Deleting the last image reference removes its prepared files. This detects accidental corruption. Only the trusted owner of the store should have write access.

Each guest boots independently with fresh files, memory, credentials and processes. The machine can reuse native code translated during boot through the mount helper's first reply, before the image command runs. The Docker daemon keeps this file in a private temporary directory. Direct runs and Dockerfile RUN steps use `target/machine/image-boot-code` beside the executable.

Keep the build directory private. The translations are executable and belong to this machine build. Never import them from images or share them as artifacts. The file is optional. Removing it costs one cold start. The machine ignores symlinks, files owned by other users and files with group or other permissions. It checks the build ID and saved format, starts with fresh page mappings and verifies guest code before reuse.

## Use the Docker CLI

Build the machine first. Keep the endpoint in a private directory and use a trusted client.

```sh
./harness.sh dockerd -H "unix://$PWD/.images/docker.sock"
```

In another terminal in the same checkout, use a subshell to leave the normal Docker context unchanged.

```sh
(
  unset DOCKER_CONTEXT DOCKER_TLS_VERIFY DOCKER_CERT_PATH DOCKER_API_VERSION
  export DOCKER_HOST="unix://$PWD/.images/docker.sock"
  DOCKER_BUILDKIT=0 docker build -t demo:local examples/hello
  docker run --rm demo:local
  docker run -d --name check alpine:3.22 sleep 120
  docker exec check /bin/echo ready
  docker logs check
  docker stop check
  docker wait check
  docker rm check
)
```

The endpoint supports basic image operations and container create, start, attach, list, inspect, rename, exec, logs, wait, stop, kill and removal. A running container keeps its files between commands. Container records and logs live only for the lifetime of this server. Create a new container after exit.

This is an experimental subset. Use trusted images and contexts. The socket has owner-only permissions. There is no remote API, BuildKit service, persistent volume manager, bind mount support, registry login, push, privileged mode, automatic restart or full Compose support. API options outside the tested subset may be rejected or ignored. The VM and image loader have not been audited as a security boundary.

## PostgreSQL smoke test

The GitHub Actions harness runs `./harness.sh postgres` against the pinned arm64 variant of the official PostgreSQL 16 Alpine image. It uses the image's entrypoint, an empty data directory, a 1 GiB machine, a 64 MiB shared memory mount, 8 MiB of shared buffers and at most ten database connections. A temporary password exists only for the test.

1. Wait for a TCP listener on a loopback port and query the actual database, user, version and guest port with host `psql`.
2. Verify five more independent psql clients with fresh TCP connections and password authentication.
3. Reject a wrong password, create a table, insert a row and read it after reconnecting.
4. Read the committed row again with the guest's own `psql` over a Unix socket.
5. Request a fast PostgreSQL shutdown and require exit status zero.

The guest has a writable tmpfs at `/dev/shm` for interprocess shared memory. Each container uses a single guest CPU. The [two-CPU Linux experiment](README.md#development) runs a separate console machine with shared WebAssembly memory and atomic operations.

Use `--repeat N` for fresh databases and `--with-go-linux` for an interleaved comparison. The [performance guide](CONTAINER-PERFORMANCE.md) describes the measurements, the upstream CLI cases, and how to reproduce a change on GitHub Actions.
