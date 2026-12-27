//go:build windows

package prozess

import (
	"os/exec"
	"sync"
	"syscall"
	"unsafe"

	"golang.org/x/sys/windows"
)

// jobs merkt sich zu jedem gestarteten Befehl sein Job-Objekt.
var jobs sync.Map

// UNGEPRÜFT: Diese Datei ist unter Linux nur übersetzt (GOOS=windows go vet), nie gelaufen.
//
// vorbereite sorgt dafür, dass kein schwarzes Konsolenfenster aufgeht und dass beim Abbruch der
// ganze Prozessbaum endet (powershell.exe -> Build.bat -> UnrealBuildTool -> cl.exe ...).
// Dazu kommt das Programm in ein Job-Objekt mit KILL_ON_JOB_CLOSE.
func vorbereite(cmd *exec.Cmd) (aufraeumen func(), err error) {
	job, err := windows.CreateJobObject(nil, nil)
	if err != nil {
		return nil, err
	}
	info := windows.JOBOBJECT_EXTENDED_LIMIT_INFORMATION{
		BasicLimitInformation: windows.JOBOBJECT_BASIC_LIMIT_INFORMATION{
			LimitFlags: windows.JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE,
		},
	}
	if _, err := windows.SetInformationJobObject(job, windows.JobObjectExtendedLimitInformation,
		uintptr(unsafe.Pointer(&info)), uint32(unsafe.Sizeof(info))); err != nil {
		windows.CloseHandle(job)
		return nil, err
	}
	cmd.SysProcAttr = &syscall.SysProcAttr{
		HideWindow:    true,
		CreationFlags: windows.CREATE_NO_WINDOW | windows.CREATE_NEW_PROCESS_GROUP,
	}
	cmd.Cancel = func() error {
		return windows.TerminateJobObject(job, 1)
	}
	jobs.Store(cmd, job)
	return func() {
		jobs.Delete(cmd)
		windows.CloseHandle(job) // beendet durch KILL_ON_JOB_CLOSE auch übrig gebliebene Kinder
	}, nil
}

// leise gibt dem Programm den niedrigsten Vorrang. Unter Windows erben ihn alle Kinder.
func leise(cmd *exec.Cmd) { cmd.SysProcAttr.CreationFlags |= windows.IDLE_PRIORITY_CLASS }

// nachStart hängt den gestarteten Prozess in das Job-Objekt. Kinder, die er danach startet,
// gehören automatisch dazu.
func nachStart(cmd *exec.Cmd) error {
	v, ok := jobs.Load(cmd)
	if !ok {
		return nil
	}
	h, err := windows.OpenProcess(windows.PROCESS_SET_QUOTA|windows.PROCESS_TERMINATE, false, uint32(cmd.Process.Pid))
	if err != nil {
		return err
	}
	defer windows.CloseHandle(h)
	return windows.AssignProcessToJobObject(v.(windows.Handle), h)
}
