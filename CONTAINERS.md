# Containers in blood-linux

Run a Linux arm64 image inside a fresh Linux machine. The built-in commands need no Docker installation. An optional Unix socket accepts a subset of the Docker Engine API.

## Run an image

Follow the [quick start](README.md#quick-start) to put `blood-linux` on your `PATH` and build the machine. You can also use `./blood-linux` from the repository root. Run `blood-linux run --help` to list options.

```sh
blood-linux pull alpine:3.22
blood-linux run --rm --pull never alpine:3.22 /bin/echo ready
blood-linux run -w /work -e WORD=hello alpine:3.22 sh -c 'echo "$PWD $WORD"'
printf 'one\ntwo\n' | blood-linux run -i alpine:3.22 cat
```

Each run gets a private root filesystem. The program runs with the image's entrypoint, arguments, environment, working directory and user. Supply arguments after the image to replace the default command. Use `--entrypoint PATH` to override its entrypoint. Exit status, stdout and stderr travel over AF_VSOCK. Each guest starts with one CPU unless you request more.

| Option | Effect |
|---|---|
| `--pull always`, `missing` or `never` | Choose when to fetch an image. The default is `missing`. |
| `--platform linux/arm64` | Select the supported architecture. |
| `-i`, `-t` | Forward stdin or request a guest terminal. A terminal combines output streams. |
| `-d --name NAME` | Start a single-CPU container in the background and keep its main terminal available for [live snapshots](#live-snapshots). |
| `-u USER[:GROUP]`, `-w DIR` | Use numeric IDs or names from the image, and an absolute working directory. |
| `-e KEY=VALUE`, `-e KEY` | Supply a value or explicitly pass an existing host variable. |
| `-v NAME:/dir[:ro]`, `--mount type=volume,src=NAME,dst=/dir` | Attach a [named volume](#named-volumes) inside this guest. |
| `--cpus 2` | Give Linux 1 to 16 CPUs. [Multi-CPU guests](MACHINE.md#multiple-cpus) use a JIT per CPU on supported hosts and require a separate first build. |
| `-m 1g` | Set guest RAM. The default is 256 MiB and increases for larger images. The range is 128 to 4095 MiB. The [minimum increases above 10 CPUs](MACHINE.md#multiple-cpus). |
| `-p 127.0.0.1:25432:5432` | Publish a TCP port on the host loopback interface. The shorter form `-p 25432:5432` also binds only to loopback. |
| `--timeout-ms N`, `--max-output BYTES` | Bound a command or its combined output. Zero means unlimited. |
| `--rm` | Accepted on foreground runs, which discard the machine on exit. Use `blood-linux rm NAME` for stopped background instances. |

`blood-linux exec PROGRAM` starts a fresh machine with the small built-in userspace. Use `blood-linux exec --container NAME PROGRAM` to run another command in a named container. The optional Docker endpoint has its own containers, managed through `docker exec` and the other Docker commands.

## Live snapshots

Use a live snapshot when tests need the same running processes, open files and database state. Use a [volume clone](#named-volumes) when you need a named disk to attach to a fresh machine. Both work as a regular user. Start with the [Alpine example](README.md#clone-a-running-container) for a short walkthrough.

| Command | What happens |
|---|---|
| `blood-linux run -d --name db IMAGE …` | Start the main program on a detachable terminal. The command returns after the guest acknowledges its PID. An application may still be initializing. |
| `blood-linux ps` or `ps -a` | Show running or all named instances in this store, their guest PIDs and published ports. PIDs are local to each guest. |
| `blood-linux logs db` | Print combined output from this instance's main terminal. Each copy starts a new log. |
| `blood-linux exec --container db -u postgres id` | Run another process. It inherits the launch environment, working directory and user unless overridden. |
| `blood-linux snapshot create db [ready]` | Pause the guest and save memory and all mounted disks. The source continues afterwards. The default snapshot name is `db`. Choose an unused name. |
| `blood-linux snapshot ls` | List saved names. They occupy a separate namespace from containers. |
| `blood-linux restore ready --name copy [-p HOST:GUEST]` | Resume the saved process in a new background machine. Choose new port mappings on each restore. The entrypoint and initialization scripts have already run. |
| `blood-linux stop db` and `blood-linux wait db` | Send the image's stop signal or TERM, then KILL after ten seconds. Use `stop -s INT db` to choose a signal. `wait` prints the guest exit code after disk release. |
| `blood-linux rm db` | Remove a stopped instance, including its logs and private disk copies. Original named volumes and snapshots remain. |
| `blood-linux snapshot rm ready` | Delete the saved state. Running copies continue independently. |

Use the same `BLOOD_IMAGE_STORE` throughout. Names begin with a letter or digit and may also contain `.`, `-` or `_`. Each named machine has its own relay process, which exits with the machine. There is no shared daemon. Detached runs use one CPU, have no interactive stdin and exclude `--rm`, `--timeout-ms` and `--max-output`.

Close TCP clients and finish `exec` sessions before saving. The command retries briefly if a connection is draining, then reports a busy container. Host connections cannot move to another machine. Each copy has private writable memory and private copies of all disks, including read-only mounts, which remain read-only. Storage uses filesystem clones where available and sparse copies elsewhere. Allow space for RAM, translations and disks.

Use `blood-linux snapshot create --verbose db ready` to see two intervals. The first includes waiting for clients to drain, parking Linux and copying the state through guest release. The source can then work while the host syncs those copies. The total includes synchronization and publication. Wait for a successful exit before restoring.

If a save is interrupted, check `blood-linux snapshot ls` before retrying. A published name is complete. If no snapshot appeared, the next save from that container reclaims unfinished files. Removing the stopped container also clears them.

**Use only local, trusted snapshots with the same machine build.** Saved memory can include secrets, cached application randomness and process identities. Each restore inherits them. Use disposable test credentials. Treat `instances-v1` and `snapshots-v1` inside the store as sensitive. Keep them out of Git, archives and CI artifacts. Image `save` and `load` handle images only. See [the machine guide](MACHINE.md#live-container-snapshots) for consistency checks and build requirements.

### Clone a running PostgreSQL server

Install `e2fsprogs`, `openssl` and the [PostgreSQL client tools](README.md#test-postgresql). Choose unused names and loopback ports. This example uses a new named volume, one server and two private copies. Run all blocks in the same host shell.

```sh
export POSTGRES_PASSWORD="$(openssl rand -hex 16)"
export PGPASSWORD="$POSTGRES_PASSWORD" PGSSLMODE=disable
blood-linux run -d --name db -m 1g -p 25431:5432 \
  -v pg-data:/var/lib/postgresql/data -e POSTGRES_PASSWORD \
  postgres:16-alpine postgres -c shared_buffers=8MB -c max_connections=10 \
  -c jit=off -c 'listen_addresses=*'
pg_isready -h 127.0.0.1 -p 25431 -U postgres
```

Repeat `pg_isready` until the server accepts connections. Use `blood-linux logs db` to check initialization. Each `psql` below closes its connection before the next command.

```sh
query_copy() {
  psql -XqAtw -v ON_ERROR_STOP=1 -h 127.0.0.1 -p "$1" -U postgres -d postgres -c "$2"
}
query_copy 25431 "CREATE TABLE sample AS SELECT 'base' AS value"
blood-linux snapshot create db ready
blood-linux restore ready --name left  -p 25432:5432
blood-linux restore ready --name right -p 25433:5432
query_copy 25432 "UPDATE sample SET value = 'left'"
for port in 25431 25432 25433; do
  query_copy "$port" "SELECT pg_postmaster_start_time(), value FROM sample"
done
```

Expect the same server start time on all three ports and values `base`, `left` and `base`. To keep the changes on `left`, take another snapshot before stopping it. For cleanup, check that `wait` prints three zeroes before deleting the test data.

```sh
blood-linux stop -s INT db left right
blood-linux wait db left right
```

```sh
blood-linux rm db left right
blood-linux snapshot rm ready
blood-linux volume rm pg-data
unset POSTGRES_PASSWORD PGPASSWORD PGSSLMODE
```

## Named volumes

A named volume is a sparse ext4 disk in `$BLOOD_IMAGE_STORE/volumes-v1`. The default store is `.images` under the checkout. Set the same absolute `BLOOD_IMAGE_STORE` for commands and the optional Engine to share volumes. Keep it private. Only the guest mounts the disk. The host needs no loop device, privileged mount or Docker service.

Install `e2fsprogs` to create disks. On macOS, `brew install e2fsprogs` works with the standard Homebrew prefixes. If you have an older machine binary, rebuild with `blood-linux build` so it can inherit volume descriptors. Pick unused names for the examples below.

```sh
blood-linux volume create --size 512m seed
blood-linux volume ls
blood-linux volume inspect seed
blood-linux run -v seed:/work alpine:3.22 sh -c 'echo saved > /work/value'
blood-linux volume clone seed branch
blood-linux run --mount type=volume,src=branch,dst=/db alpine:3.22 cat /db/value
blood-linux volume rm branch seed
```

- Names start with an ASCII letter or digit and can also contain `.`, `_` and `-`. The limit is 255 characters. Mounting a name that does not yet exist creates a 256 MiB disk. Creating an existing name leaves it intact. An explicit size must agree with the existing capacity. Use bytes, `m` for MiB or `g` for GiB, in whole MiB of at least 32 MiB. Allow space for ext4 metadata and the journal.
- The first writable mount copies an existing image directory into the volume. Use `-v seed:/work:nocopy` or `--mount type=volume,src=seed,dst=/work,volume-nocopy` to start empty. This initialization happens once. A first read-only mount exposes an empty directory and leaves initialization to the first writer.
- Use `--mount type=volume,src=seed,dst=/settings,volume-subpath=config,readonly` to mount just one existing directory or regular file. The subpath must be relative to the volume root. Absolute paths, `.`, `..` and symbolic links are rejected. The whole disk still follows the reader and writer rules. Guest root can see its block devices. Use separate volumes for data that other guests should never see.
- Use `:ro` or `readonly` for read-only access. One writer or several readers can attach a disk. A writer excludes readers. A machine accepts up to 16 distinct volumes at non-overlapping absolute directories. The target must be below the image root and outside `/dev`, `/proc` and `/sys`. No path component can be a symlink. Host bind mounts and anonymous volumes are unsupported.
- Stop all users of the source before `volume clone SOURCE DESTINATION`. The destination must be new. On a filesystem that supports cloning, APFS or Linux reflinks share blocks until the first write. Elsewhere the harness streams a sparse copy. Use `volume clone --verbose SOURCE DESTINATION` to see which method ran. Both paths publish the complete disk by rename. Cloning preserves the filesystem identity, permissions and contents, including any credentials. It copies no processes or memory.
- A normal exit synchronizes and unmounts the guest disk before releasing its lock. With a named volume, foreground runs forward `SIGINT`, `SIGTERM` and `SIGHUP` to the guest command. Wait for database shutdown before cloning. A forced machine or host shutdown can require filesystem and application recovery on the next writable mount.
- Direct runs, `--rm`, `docker rm -v` and daemon shutdown leave named data in place. `volume rm` deletes the disk permanently and refuses active disks and references from existing containers, including stopped ones. Remove the container first. The disk has no host mountpoint.

## Build and transfer images

Run this example from the repository root. Build contexts, Dockerfile paths and archive paths are relative to the directory where you invoke `blood-linux`.

```sh
blood-linux build --build-arg MESSAGE=welcome -t demo:v1 examples/hello
blood-linux run demo:v1
blood-linux tag demo:v1 demo:latest
blood-linux images
blood-linux inspect demo:v1
blood-linux save -o /tmp/demo.tar demo:v1
blood-linux load -i /tmp/demo.tar
blood-linux rmi demo:latest
```

The [example](examples/hello/Dockerfile) runs a command in a build stage, then copies its output into a second stage. The command above prints `welcome from Linux`. Pass `--build-arg BASE=...` to select a different local Alpine reference. Each RUN executes inside a guest. Add `--cpus 2` to `blood-linux build` to run each step with two CPUs. The image itself carries no CPU count. Choose it again at launch. The builder computes added, changed and deleted files before publishing the result. Stages within a build can share a verified base tree. A new build executes its RUN steps again.

- Supply a directory with a Dockerfile and optional `.dockerignore`, or `-` for a Dockerfile or tar context on stdin. Use `-f FILE`, `--target STAGE`, `--build-arg KEY=VALUE`, `--pull` and `-t NAME` as needed.
- The subset includes FROM, named stages, scratch, ARG, ENV, WORKDIR, USER, SHELL, RUN, COPY, local ADD, ENTRYPOINT and CMD. COPY supports `--from`, `--chown` and numeric `--chmod`. LABEL, EXPOSE, VOLUME and STOPSIGNAL are image metadata. Use an explicit named mount at run time to persist data under a VOLUME path.
- Unsupported features include remote contexts and ADD sources, BuildKit directives, network package installation in RUN, secrets, cache mounts and reusing RUN results from a previous build. An unsupported instruction fails the build. A failed RUN leaves the previous tag intact.
- Pulls use anonymous HTTPS registry access. Pin a reference with `@sha256:…` for repeatability. The loader accepts Docker save tar files and OCI layouts in tar form. It checks stored blob sizes and digests, uncompressed layer IDs and archive paths. Large images may exceed the 512 MiB archive or expanded layer budget. The loader does not reproduce every Linux file attribute.
- The local store defaults to the ignored `.images/` directory. Set `BLOOD_IMAGE_STORE` to isolate a project. Removing tags and manifests can leave unreferenced blobs on disk. A prepared image can be reused after the archive and source layers have been verified. The host can check these concurrently. Keep the store private. Never check an image, guest archive or snapshot into Git.

### What gets reused

During a Dockerfile build, `RUN` and `COPY --from` can use a single copy of the verified base layers. Each command gets its own file index. Changes from a RUN enter the image as a new layer. Runtime directories and another stage's changes stay out of the base. `COPY --chown` resolves names in the destination stage, even when the source stage has different user and group files.

A single-image import prepares the image files while the verified layer tree is available. A pull can prepare them on first use. The store keeps `prepared-v1/<image-id>.files` and `.json` for that image. The metadata binds the manifest, expanded size, account records and payload digest. The prepared files contain only the image payload. The machine, boot archive, guest helper and running state stay separate.

Each image launch verifies the configuration and layer digests, checks the prepared data and passes the checked file descriptor to a fresh machine. A damaged cache is rebuilt from verified layers. A different working directory bypasses the cache. Deleting the last image reference removes its prepared files. This detects accidental corruption. Only the trusted owner of the store should have write access.

An ordinary `run` boots independently with fresh files, memory, credentials and processes. The single-CPU machine can reuse native code translated during boot through the mount helper's first reply, before the image command runs. The Docker daemon keeps this file in a private temporary directory. Direct runs and Dockerfile RUN steps use `target/machine/image-boot-code` beside the executable.

Keep the build directory private. The translations are executable and belong to this machine build. Never import them from images or share them as artifacts. The file is optional. Removing it costs one cold start. The machine ignores symlinks, files owned by other users and files with group or other permissions. It checks the build ID and saved format, starts with fresh page mappings and verifies guest code before reuse.

## Use the Docker CLI

Build the machine first. Keep the endpoint in a private directory and use a trusted client.

```sh
blood-linux dockerd -H "unix://$PWD/.images/docker.sock"
```

In another terminal in the same checkout, use a subshell to leave the normal Docker context unchanged. If you use `blood-linux` there too, add the checkout's `bin` directory to `PATH` in that terminal.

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

For multi-CPU containers, run `blood-linux build --cpus 2` once before using `docker run --cpus 2` on this endpoint. The same build serves every count through 16. The endpoint maps whole `NanoCpus` values to guest processors. It rejects fractional quotas and CPU affinity controls. The setting determines how many processors the guest sees. It does not reserve host cores. A later `docker exec` uses the running guest's CPUs.

The endpoint supports basic image operations and container create, start, attach, list, inspect, rename, exec, logs, wait, stop, kill and removal. The Docker CLI can create, list, inspect and remove local volumes. Use `docker volume create -o size=512m NAME` to choose the size. Cloning is a built-in `blood-linux volume clone` command. A running container keeps its files between commands. Container records and logs live only for the lifetime of this server. Create a new container after exit.

This is an experimental subset. Use trusted images and contexts. The socket has owner-only permissions. There is no remote API, BuildKit service, remote volume driver, bind mount support, registry login, push, privileged mode, automatic restart or full Compose support. API options outside the tested subset may be rejected or ignored. The VM and image loader have not been audited as a security boundary.

## Clone a PostgreSQL database

GitHub Actions runs `blood-linux volume-tests --postgres` on all three hosts and adds `--repeat 5` on Linux. It uses the official PostgreSQL 16 Alpine image, inserts a row, removes the container and reattaches the same disk to a new container. It verifies the row and PostgreSQL system identifier, starts two clones on separate loopback ports, updates both concurrently running databases and checks the original through a daemonless run. The suite also checks the three filesystems offline with `e2fsck -fn`. The optional `--repeat N` adds [paired trials](CONTAINER-PERFORMANCE.md#initialized-postgresql-volumes) of empty and cloned disks after the correctness checks.

To try it by hand, start the private [Engine](#use-the-docker-cli) in a separate terminal. In the same checkout, use new volume names and a temporary password. The following commands use the same store for both interfaces.

```sh
unset DOCKER_CONTEXT DOCKER_TLS_VERIFY DOCKER_CERT_PATH DOCKER_API_VERSION
export DOCKER_HOST="unix://$PWD/.images/docker.sock"
export POSTGRES_PASSWORD="$(openssl rand -hex 20)"
blood-linux pull postgres:16-alpine
docker volume create pg-base
docker run -d --name seed --pull never -m 1g -e POSTGRES_PASSWORD \
  -v pg-base:/var/lib/postgresql/data postgres:16-alpine
docker exec seed pg_isready -h 127.0.0.1 -U postgres
```

Wait until `pg_isready` reports that the server accepts connections. Insert a row and stop the database cleanly. Check that `docker wait` returns zero before continuing.

```sh
docker exec seed psql -U postgres -c "CREATE TABLE sample AS SELECT 'base' AS value"
docker kill -s INT seed
docker wait seed
docker rm -v seed
blood-linux volume clone pg-base test-a
blood-linux volume clone pg-base test-b
docker run -d --name a --pull never -m 1g -e POSTGRES_PASSWORD \
  -v test-a:/var/lib/postgresql/data postgres:16-alpine
docker run -d --name b --pull never -m 1g -e POSTGRES_PASSWORD \
  -v test-b:/var/lib/postgresql/data postgres:16-alpine
```

Once both servers are ready, update only `a`. The query on `b` should still print `base`. Each clone inherits the original password. Changing `POSTGRES_PASSWORD` on a later launch does not reset an initialized cluster.

```sh
docker exec a psql -U postgres -c "UPDATE sample SET value = 'changed'"
docker exec b psql -U postgres -Atc "SELECT value FROM sample"
docker kill -s INT a b
docker wait a b
docker rm a b
blood-linux volume rm test-a test-b pg-base
unset POSTGRES_PASSWORD
```

## PostgreSQL smoke test

The GitHub Actions harness runs `blood-linux postgres` against the pinned arm64 variant of the official PostgreSQL 16 Alpine image. It uses the image's entrypoint, an empty data directory, a 1 GiB machine, a 64 MiB shared memory mount, 8 MiB of shared buffers and at most ten database connections. A temporary password exists only for the test.

1. Wait for a TCP listener on a loopback port and query the actual database, user, version and guest port with host `psql`.
2. Verify five more independent psql clients with fresh TCP connections and password authentication.
3. Reject a wrong password, create a table, insert a row and read it after reconnecting.
4. Read the committed row again with the guest's own `psql` over a Unix socket.
5. Request a fast PostgreSQL shutdown and require exit status zero.

The guest has a writable tmpfs at `/dev/shm` for interprocess shared memory. PostgreSQL processes can share memory at any CPU count. The smoke test uses one CPU with guest JIT translation. This was the [fastest configuration for an empty database](CONTAINER-PERFORMANCE.md#how-cpu-configuration-affects-initialization) on both tested hosts.

For a [two-CPU guest](MACHINE.md#multiple-cpus), select `smp-databases` in [Profile](.github/workflows/profile.yml). To check persistence, select `smp-postgres`. It commits two concurrent updates and [reopens the same database](CONTAINER-PERFORMANCE.md#reopening-the-same-database) on two CPUs and then three.

Use `--repeat N` for fresh databases and `--with-go-linux` for an interleaved comparison. The [performance guide](CONTAINER-PERFORMANCE.md) describes the measurements, the upstream CLI cases, and how to reproduce a change on GitHub Actions.
