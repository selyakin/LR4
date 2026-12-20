package main

import (
	"flag"
	"fmt"
	"os"
	"time"
)

func main() {
	fileName := flag.String("file", "students.csv", "путь к CSV-файлу")
	threads := flag.Int("threads", 4, "количество горутин")
	flag.Parse()
	if *threads < 1 || *threads > 256 {
		fmt.Fprintln(os.Stderr, "Количество горутин должно быть от 1 до 256.")
		os.Exit(1)
	}

	students, err := LoadStudents(*fileName)
	if err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка загрузки CSV:", err)
		os.Exit(1)
	}

	if *threads > len(students) {
		*threads = len(students)
	}

	sequentialStart := time.Now()
	sequential := CountStudentsSequential(students)
	sequentialTime := time.Since(sequentialStart)

	parallelStart := time.Now()
	parallel := CountStudentsParallel(students, *threads)
	parallelTime := time.Since(parallelStart)

	fmt.Println("Задание 2. ТОП-3 школы по количеству стобалльников ЕГЭ")
	fmt.Printf("Файл: %s | Загружено школьников: %d\n", *fileName, len(students))
	fmt.Printf("\nПоследовательный поиск (школ: %d):\n", len(sequential))
	PrintTopSchools(sequential)
	fmt.Printf("Время: %s\n", sequentialTime)
	fmt.Printf("\nПараллельный поиск (горутин: %d, школ: %d):\n", *threads, len(parallel))
	PrintTopSchools(parallel)
	fmt.Printf("Время: %s\n", parallelTime)

	if len(sequential) != len(parallel) {
		fmt.Fprintln(os.Stderr, "Ошибка: последовательный и параллельный результаты различаются.")
		os.Exit(2)
	}
	for i := range sequential {
		if sequential[i] != parallel[i] {
			fmt.Fprintln(os.Stderr, "Ошибка: последовательный и параллельный результаты различаются.")
			os.Exit(2)
		}
	}
	fmt.Println("\nПроверка: результаты совпадают.")
}
