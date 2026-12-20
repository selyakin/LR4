package main

import (
	"bufio"
	"fmt"
	"io"
	"os"
)

type Request struct {
	Process int
	Amount  Resources
}

type ScenarioConfig struct {
	Bank     Banker
	Requests []Request
}

func readResources(input io.Reader, count int) (Resources, error) {
	values := make(Resources, count)
	for j := range values {
		if _, err := fmt.Fscan(input, &values[j]); err != nil || values[j] < 0 || values[j] > 2147483647 {
			return nil, fmt.Errorf("некорректное количество ресурсов")
		}
	}
	return values, nil
}

func loadScenario(fileName string) (ScenarioConfig, error) {
	var config ScenarioConfig
	file, err := os.Open(fileName)
	if err != nil {
		return config, err
	}
	defer file.Close()
	input := bufio.NewReader(file)

	var n, m int
	if _, err := fmt.Fscan(input, &n, &m); err != nil || n < 1 || n > 1000 || m < 1 || m > 1000 {
		return config, fmt.Errorf("некорректное число процессов или типов ресурсов")
	}
	bank := &config.Bank
	bank.Available, err = readResources(input, m)
	if err != nil {
		return config, fmt.Errorf("ошибка в векторе Available: %w", err)
	}
	bank.Allocation = make([]Resources, n)
	for i := range bank.Allocation {
		bank.Allocation[i], err = readResources(input, m)
		if err != nil {
			return config, fmt.Errorf("ошибка в матрице Allocation: %w", err)
		}
	}
	bank.Need = make([]Resources, n)
	for i := range bank.Need {
		maximum, err := readResources(input, m)
		if err != nil {
			return config, fmt.Errorf("ошибка в матрице Max: %w", err)
		}
		bank.Need[i] = make(Resources, m)
		for j, value := range maximum {
			if bank.Allocation[i][j] > value {
				return config, fmt.Errorf("выдано больше максимума для P%d", i)
			}
			bank.Need[i][j] = value - bank.Allocation[i][j]
		}
	}

	var count int
	if _, err := fmt.Fscan(input, &count); err != nil || count < 0 {
		return config, fmt.Errorf("некорректное количество запросов")
	}
	for i := 0; i < count; i++ {
		var request Request
		if _, err := fmt.Fscan(input, &request.Process); err != nil || request.Process < 0 || request.Process >= n {
			return config, fmt.Errorf("неверный номер процесса в запросе №%d", i+1)
		}
		request.Amount, err = readResources(input, m)
		if err != nil {
			return config, fmt.Errorf("ошибка в запросе №%d: %w", i+1, err)
		}
		config.Requests = append(config.Requests, request)
	}
	return config, nil
}

func printOrder(order []int) {
	fmt.Print("Безопасная последовательность: ")
	for i, p := range order {
		if i > 0 {
			fmt.Print(" -> ")
		}
		fmt.Printf("P%d", p)
	}
	fmt.Println()
}

func runScenario(config *ScenarioConfig) {
	bank := &config.Bank
	fmt.Printf("Процессов: %d | Типов ресурсов: %d\n", len(bank.Need), len(bank.Available))
	order, ok := bank.IsSafe()
	if !ok {
		fmt.Println("Состояние небезопасно. Безопасной последовательности нет.")
		return
	}
	printOrder(order)
	for _, request := range config.Requests {
		fmt.Printf("\nЗапрос P%d:", request.Process)
		for _, value := range request.Amount {
			fmt.Printf(" %d", value)
		}
		fmt.Println()
		result, order := bank.Request(request.Process, request.Amount)
		switch result {
		case Granted:
			fmt.Println("Запрос удовлетворён.")
			printOrder(order)
		case ExceedsNeed:
			fmt.Println("Отказ: превышена потребность процесса.")
		case Wait:
			fmt.Println("Ожидание: недостаточно свободных ресурсов.")
		case Unsafe:
			fmt.Println("Отказ: выдача приведёт к небезопасному состоянию.")
		}
	}
}
