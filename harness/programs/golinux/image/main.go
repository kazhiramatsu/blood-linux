// Compare the arm64 Alpine fixture with blood-linux on the same runner.
package main

import (
	"context"
	"fmt"
	"log"
	"os"
	"strconv"
	"time"

	linux "github.com/goccy/go-linux"
	"github.com/goccy/go-linux/oci"
)

func main() {
	if err := run(os.Args[1:]); err != nil {
		if len(os.Args) >= 5 && os.Args[1] == "postgres" {
			_ = os.WriteFile(os.Args[4]+"/exit", []byte("1"), 0600)
		}
		log.Fatal(err)
	}
}

func run(args []string) error {
	if len(args) < 3 {
		return fmt.Errorf("expected operation, archive and cache")
	}
	image, err := oci.Load(args[1], oci.Options{CacheDir: args[2], Platform: oci.LinuxARM64})
	if err != nil {
		return err
	}
	defer image.Close()
	if args[0] == "load" {
		return nil
	}
	cfg := linux.Config{Image: image, CPU: linux.CPUConfig{JIT: linux.BasicBlockJIT}}
	if args[0] == "smp" {
		if len(args) < 5 {
			return fmt.Errorf("expected CPU count and a command")
		}
		n, err := strconv.Atoi(args[3])
		if err != nil || n < 2 || n > linux.MaxCPUs {
			return fmt.Errorf("invalid CPU count %q", args[3])
		}
		cfg.CPU.Count = n
		cfg.Limits.MemoryBytes = 256 << 20
	}
	if args[0] == "postgres" {
		cfg.Limits.MemoryBytes = 1 << 30
		cfg.Process.Env = []string{"POSTGRES_PASSWORD=" + os.Getenv("POSTGRES_PASSWORD"), "POSTGRES_INITDB_ARGS=" + os.Getenv("POSTGRES_INITDB_ARGS")}
	}
	vm, err := linux.New(cfg)
	if err != nil {
		return err
	}
	defer vm.Close()
	ctx := context.Background()
	switch args[0] {
	case "smp":
		cmd := vm.Command(args[4], args[5:]...)
		cmd.Stdout, cmd.Stderr = os.Stdout, os.Stderr
		return cmd.Run(ctx)
	case "postgres":
		if len(args) < 6 {
			return fmt.Errorf("expected private directory, port and server arguments")
		}
		return postgres(vm, args[4], args[5:])
	case "start":
		cmd := vm.Command("/bin/echo", "ready")
		cmd.Stdout, cmd.Stderr = os.Stdout, os.Stderr
		return cmd.Run(ctx)
	case "exec":
		if len(args) != 4 {
			return fmt.Errorf("expected sample count")
		}
		n, err := strconv.Atoi(args[3])
		if err != nil {
			return err
		}
		for i := 0; i <= n; i++ {
			start := time.Now()
			out, err := vm.Command("/bin/echo", "ready").Output(ctx)
			elapsed := time.Since(start)
			if err != nil {
				return err
			}
			if string(out) != "ready\n" {
				return fmt.Errorf("unexpected exec output")
			}
			if i > 0 {
				fmt.Println("exec", elapsed.Nanoseconds())
			}
		}
		return nil
	case "layer":
		if len(args) < 5 {
			return fmt.Errorf("expected output file and RUN arguments")
		}
		// Only the benchmark's RUN on the pinned Alpine base. The same
		// Blood builder computes the diff and assembles both final images.
		cmd := vm.Command(args[4], args[5:]...)
		cmd.Stdout, cmd.Stderr = os.Stdout, os.Stderr
		if err := cmd.Run(ctx); err != nil {
			return err
		}
		out, err := os.Create(args[3])
		if err != nil {
			return err
		}
		defer out.Close()
		tar := vm.Command("/bin/tar", "-cf", "-", "--exclude=./dev/*", "--exclude=./sys/*", "--exclude=./proc/*", "--exclude=./run/*", ".")
		tar.Dir, tar.Stdout, tar.Stderr = "/", out, os.Stderr
		return tar.Run(ctx)
	default:
		return fmt.Errorf("unknown operation %q", args[0])
	}
}

// The Blood harness probes the published TCP port with the same host clients
// on both engines, then writes to stdin to request a clean shutdown.
func postgres(vm *linux.Machine, port string, args []string) error {
	listener, err := vm.Publish("tcp", "127.0.0.1:"+port, "127.0.0.1:5432")
	if err != nil {
		return err
	}
	defer listener.Close()
	cmd := vm.Entrypoint(args...)
	ctx, cancel := context.WithTimeout(context.Background(), 4*time.Minute)
	defer cancel()
	if err := cmd.Start(ctx); err != nil {
		return err
	}
	done := make(chan error, 1)
	go func() { done <- cmd.Wait() }()
	stop := make(chan struct{})
	go func() {
		var b [1]byte
		_, _ = os.Stdin.Read(b[:])
		close(stop)
	}()
	select {
	case <-done:
		return fmt.Errorf("guest PostgreSQL exited before the host finished")
	case <-ctx.Done():
		return ctx.Err()
	case <-stop:
	}
	if err := cmd.Signal(linux.SIGINT); err != nil {
		return err
	}
	select {
	case err := <-done:
		return err
	case <-time.After(30 * time.Second):
		return fmt.Errorf("guest PostgreSQL did not shut down")
	}
}
