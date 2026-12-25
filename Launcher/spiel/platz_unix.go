//go:build !windows

package spiel

import (
	"errors"
	"os"
	"path/filepath"
	"syscall"
)

func istVoll(err error) bool { return errors.Is(err, syscall.ENOSPC) }

// Frei liefert den freien Platz auf dem Laufwerk von ordner. Der Ordner muss noch nicht da sein.
func Frei(ordner string) (int64, error) {
	for {
		if _, err := os.Stat(ordner); err == nil || filepath.Dir(ordner) == ordner {
			break
		}
		ordner = filepath.Dir(ordner)
	}
	var s syscall.Statfs_t
	err := syscall.Statfs(ordner, &s)
	return int64(s.Bavail) * int64(s.Bsize), err
}
