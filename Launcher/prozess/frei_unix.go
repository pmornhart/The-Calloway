//go:build !windows

package prozess

import (
	"os/exec"
	"path/filepath"
	"syscall"
)

// Frei startet ein Programm, das den Launcher überlebt (das Spiel).
func Frei(exe string, args ...string) (*exec.Cmd, error) {
	c := exec.Command(exe, args...)
	c.Dir = filepath.Dir(exe)
	c.SysProcAttr = &syscall.SysProcAttr{Setpgid: true}
	return c, c.Start()
}

// Verstecke gibt es nur unter Windows.
func Verstecke(*exec.Cmd) {}
