package main

import (
	"os"
	"os/exec"
	"time"

	"golang.org/x/sys/windows"

	"calloway-launcher/prozess"
)

// warteAuf wartet, bis der alte Launcher zu ist. Sonst hielte der neue ihn für ein zweites Fenster.
func warteAuf(pid int, hoechstens time.Duration) {
	h, err := windows.OpenProcess(windows.SYNCHRONIZE, false, uint32(pid))
	if err != nil {
		return
	}
	defer windows.CloseHandle(h)
	_, _ = windows.WaitForSingleObject(h, uint32(hoechstens/time.Millisecond))
}

// verknuepfungen legt den Launcher ins Startmenü und auf Wunsch auf den Desktop.
func verknuepfungen(exe string, desktop bool) error {
	skript := `$s = New-Object -ComObject WScript.Shell
$orte = @([Environment]::GetFolderPath('Programs')); if ($env:CAL_DESKTOP) { $orte += [Environment]::GetFolderPath('Desktop') }
foreach ($o in $orte) { $l = $s.CreateShortcut((Join-Path $o 'The Calloway.lnk')); $l.TargetPath = $env:CAL_EXE; $l.WorkingDirectory = Split-Path -Parent $env:CAL_EXE; $l.Save() }`
	c := exec.Command("powershell.exe", "-NoProfile", "-NonInteractive", "-Command", skript)
	c.Env = append(os.Environ(), "CAL_EXE="+exe)
	if desktop {
		c.Env = append(c.Env, "CAL_DESKTOP=1")
	}
	prozess.Verstecke(c)
	return c.Run()
}
