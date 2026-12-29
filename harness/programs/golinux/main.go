// Runs a shell script in a machine of go-linux, to compare with.
package main

import (
	"context"
	"log"
	"os"

	linux "github.com/goccy/go-linux"
)

func main() {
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
