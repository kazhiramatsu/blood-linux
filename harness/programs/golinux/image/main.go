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
	vm, err := linux.New(linux.Config{Image: image, CPU: linux.CPUConfig{JIT: linux.BasicBlockJIT}})
	if err != nil {
		return err
	}
	defer vm.Close()
	ctx := context.Background()
	switch args[0] {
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
