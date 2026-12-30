// Runs a shell script in a machine of go-linux, to compare with.
package main

import (
	"context"
	"log"
	"os"

	linux "github.com/goccy/go-linux"
	"github.com/goccy/go-linux/oci"
)

func main() {
	if len(os.Args) == 4 && os.Args[1] == "--image" {
		if err := runImage(os.Args[2], os.Args[3]); err != nil {
			log.Fatal(err)
		}
		return
	}
	script, err := os.ReadFile(os.Args[1])
	if err != nil {
		log.Fatal(err)
	}
	vm, err := linux.New(linux.Config{CPU: linux.CPUConfig{JIT: linux.BasicBlockJIT}})
	if err != nil {
		log.Fatal(err)
	}
	cmd := vm.Command("sh", "-c", string(script))
	cmd.Stdout = os.Stdout
	cmd.Stderr = os.Stderr
	if err := cmd.Run(context.Background()); err != nil {
		log.Fatal(err)
	}
	if err := vm.Close(); err != nil {
		log.Fatal(err)
	}
}

// Run the same command on the same arm64 image as the Blood harness.
func runImage(archive, cache string) error {
	image, err := oci.Load(archive, oci.Options{CacheDir: cache, Platform: oci.LinuxARM64})
	if err != nil {
		return err
	}
	defer image.Close()
	vm, err := linux.New(linux.Config{Image: image, CPU: linux.CPUConfig{JIT: linux.BasicBlockJIT}})
	if err != nil {
		return err
	}
	defer vm.Close()
	cmd := vm.Command("/bin/echo", "ready")
	cmd.Stdout = os.Stdout
	cmd.Stderr = os.Stderr
	return cmd.Run(context.Background())
}
