//go:build !windows

package main

import "time"

func warteAuf(int, time.Duration)       {}
func verknuepfungen(string, bool) error { return nil }
