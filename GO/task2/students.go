package main

import (
	"encoding/csv"
	"fmt"
	"io"
	"os"
	"sort"
	"strconv"
	"strings"
	"sync"
)

type Exam struct {
	Subject string
	Score   int
}

type Student struct {
	Name   string
	Age    int
	School int
	Exams  []Exam
}

type SchoolCounts map[int]int

func parseExams(text string) ([]Exam, error) {
	var exams []Exam
	for _, item := range strings.Split(text, ",") {
		subject, value, ok := strings.Cut(item, ":")
		subject = strings.TrimSpace(subject)
		score, err := strconv.ParseInt(strings.TrimSpace(value), 10, 32)
		if !ok || subject == "" || err != nil || score < 0 || score > 100 {
			return nil, fmt.Errorf("некорректный результат экзамена %q", item)
		}
		exams = append(exams, Exam{Subject: subject, Score: int(score)})
	}
	return exams, nil
}

func LoadStudents(fileName string) ([]Student, error) {
	file, err := os.Open(fileName)
	if err != nil {
		return nil, fmt.Errorf("не удалось открыть %q: %w", fileName, err)
	}
	defer file.Close()

	reader := csv.NewReader(file)
	reader.Comma = ';'
	reader.TrimLeadingSpace = true
	reader.FieldsPerRecord = 4
	header, err := reader.Read()
	if err != nil || strings.Join(header, ";") != "name;age;school;exams" {
		return nil, fmt.Errorf("ожидался заголовок name;age;school;exams")
	}

	var students []Student
	for {
		record, readErr := reader.Read()
		if readErr == io.EOF {
			break
		}
		if readErr != nil {
			return nil, fmt.Errorf("ошибка CSV: %w", readErr)
		}
		lineNumber, _ := reader.FieldPos(0)
		for i := range record {
			record[i] = strings.TrimSpace(record[i])
		}
		age, ageErr := strconv.ParseInt(record[1], 10, 32)
		school, schoolErr := strconv.ParseInt(record[2], 10, 32)
		if record[0] == "" || ageErr != nil || age < 1 || schoolErr != nil || school < 1 {
			return nil, fmt.Errorf("некорректные данные в строке %d", lineNumber)
		}
		exams, err := parseExams(record[3])
		if err != nil {
			return nil, fmt.Errorf("строка %d: %w", lineNumber, err)
		}
		students = append(students, Student{Name: record[0], Age: int(age), School: int(school), Exams: exams})
	}
	if len(students) == 0 {
		return nil, fmt.Errorf("в CSV-файле нет записей о школьниках")
	}
	return students, nil
}

func hasPerfectScore(student Student) bool {
	for _, exam := range student.Exams {
		if exam.Score == 100 {
			return true
		}
	}
	return false
}

func CountStudentsSequential(students []Student) SchoolCounts {
	result := make(SchoolCounts)
	for _, student := range students {
		if hasPerfectScore(student) {
			result[student.School]++
		}
	}
	return result
}

func CountStudentsParallel(students []Student, threadCount int) SchoolCounts {
	result := make(SchoolCounts)
	if len(students) == 0 {
		return result
	}
	if threadCount < 1 {
		threadCount = 1
	}
	if threadCount > len(students) {
		threadCount = len(students)
	}

	jobs := make(chan int)
	matches := make([]bool, len(students))
	var wg sync.WaitGroup
	wg.Add(threadCount)
	for worker := 0; worker < threadCount; worker++ {
		go func() {
			defer wg.Done()
			for index := range jobs {
				matches[index] = hasPerfectScore(students[index])
			}
		}()
	}
	for i := range students {
		jobs <- i
	}
	close(jobs)
	wg.Wait()

	for i, matched := range matches {
		if matched {
			result[students[i].School]++
		}
	}
	return result
}

func topSchools(counts SchoolCounts) []int {
	var schools []int
	for school := range counts {
		schools = append(schools, school)
	}
	sort.Slice(schools, func(i, j int) bool {
		a, b := schools[i], schools[j]
		if counts[a] != counts[b] {
			return counts[a] > counts[b]
		}
		return a < b
	})
	if len(schools) > 3 {
		schools = schools[:3]
	}
	return schools
}

func PrintTopSchools(counts SchoolCounts) {
	if len(counts) == 0 {
		fmt.Println("Школьников со 100 баллами не найдено.")
		return
	}
	for i, school := range topSchools(counts) {
		fmt.Printf("%d. Школа №%d | Стобалльников: %d\n", i+1, school, counts[school])
	}
}
