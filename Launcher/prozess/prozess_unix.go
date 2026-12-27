//go:build !windows

package prozess

import (
	"os/exec"
	"syscall"
)

// vorbereite legt das Programm in eine eigene Prozessgruppe. Beim Abbruch wird die ganze
// Gruppe beendet, also auch Kindprozesse.
func vorbereite(cmd *exec.Cmd) (aufraeumen func(), err error) {
	cmd.SysProcAttr = &syscall.SysProcAttr{Setpgid: true}
	cmd.Cancel = func() error {
		return syscall.Kill(-cmd.Process.Pid, syscall.SIGKILL)
	}
	return func() {}, nil
}

func nachStart(cmd *exec.Cmd) error { return nil }

func leise(*exec.Cmd) {}
