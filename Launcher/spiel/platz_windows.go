//go:build windows

package spiel

import (
	"errors"
	"os"
	"path/filepath"

	"golang.org/x/sys/windows"
)

func istVoll(err error) bool {
	return errors.Is(err, windows.ERROR_DISK_FULL) || errors.Is(err, windows.ERROR_HANDLE_DISK_FULL)
}

// Frei liefert den freien Platz auf dem Laufwerk von ordner. Der Ordner muss noch nicht da sein.
func Frei(ordner string) (int64, error) {
	p, err := windows.UTF16PtrFromString(vorhanden(ordner))
	if err != nil {
		return 0, err
	}
	var frei uint64
	err = windows.GetDiskFreeSpaceEx(p, &frei, nil, nil)
	return int64(frei), err
}

func vorhanden(o string) string {
	for {
		if _, err := os.Stat(o); err == nil || filepath.Dir(o) == o {
			return o
		}
		o = filepath.Dir(o)
	}
}
