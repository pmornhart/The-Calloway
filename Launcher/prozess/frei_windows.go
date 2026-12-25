//go:build windows

package prozess

import (
	"os/exec"
	"path/filepath"
	"syscall"

	"golang.org/x/sys/windows"
)

// Frei startet ein Programm, das den Launcher überlebt (das Spiel).
func Frei(exe string, args ...string) (*exec.Cmd, error) {
	c := exec.Command(exe, args...)
	c.Dir = filepath.Dir(exe)
	c.SysProcAttr = &syscall.SysProcAttr{CreationFlags: windows.CREATE_NEW_PROCESS_GROUP}
	return c, c.Start()
}

// Verstecke unterdrückt das schwarze Konsolenfenster.
func Verstecke(c *exec.Cmd) {
	c.SysProcAttr = &syscall.SysProcAttr{HideWindow: true, CreationFlags: windows.CREATE_NO_WINDOW}
}
