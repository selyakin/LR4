package main

import (
	"flag"
	"fmt"
	"os"
)

func main() {
	fileName := flag.String("file", "bank.txt", "путь к файлу с состоянием банка и запросами")
	flag.Parse()

	config, err := loadScenario(*fileName)
	if err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка загрузки:", err)
		os.Exit(1)
	}
	fmt.Println("Задание 3. Алгоритм банкира")
	runScenario(&config)
}
