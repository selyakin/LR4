package main

import (
	"bufio"
	"fmt"
	"os"
	"strconv"
	"time"
)

func main() {
	if len(os.Args) != 4 {
		os.Exit(1)
	}
	threads, _ := strconv.Atoi(os.Args[1])
	iterations, _ := strconv.Atoi(os.Args[2])
	rounds, _ := strconv.Atoi(os.Args[3])
	input := bufio.NewScanner(os.Stdin)

	// Функции и блокировки берутся из GO/task1 без изменения исходников.
	for input.Scan() {
		name := input.Text()
		var elapsed time.Duration
		switch name {
		case "Barrier":
			r := benchmarkBarrier(threads, rounds)
			if r.Completed != threads*rounds {
				os.Exit(2)
			}
			elapsed = r.Elapsed
		case "SpinWait":
			r := benchmarkSpinWait(threads)
			if r.Completed != threads {
				os.Exit(2)
			}
			elapsed = r.Elapsed
		default:
			var lock Locker
			switch name {
			case "Mutex":
				lock = &MutexLocker{}
			case "Semaphore":
				lock = NewSemaphoreLocker()
			case "SpinLock":
				lock = &SpinLocker{}
			case "Monitor":
				lock = NewMonitorLocker()
			default:
				os.Exit(1)
			}
			r := benchmarkLock(name, lock, threads, iterations)
			if !r.Valid || r.Operations != threads*iterations {
				os.Exit(2)
			}
			elapsed = r.Elapsed
		}
		fmt.Printf("%.6f\n", float64(elapsed)/float64(time.Millisecond))
	}
	if input.Err() != nil {
		os.Exit(1)
	}
}
