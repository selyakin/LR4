package main

import (
	"reflect"
	"testing"
)

func TestMainDataset(t *testing.T) {
	students, err := LoadStudents("students.csv")
	if err != nil {
		t.Fatal(err)
	}
	want := SchoolCounts{42: 3, 17: 2, 8: 1, 91: 1}
	if got := CountStudentsSequential(students); !reflect.DeepEqual(got, want) {
		t.Fatalf("got %v, want %v", got, want)
	}
	for _, workers := range []int{1, 3, 4, 16} {
		got := CountStudentsParallel(students, workers)
		if !reflect.DeepEqual(got, want) {
			t.Fatalf("workers=%d: got %v, want %v", workers, got, want)
		}
		if !reflect.DeepEqual(topSchools(got), []int{42, 17, 8}) {
			t.Fatalf("top: %v", topSchools(got))
		}
	}
}

func TestNoPerfectScores(t *testing.T) {
	students, err := LoadStudents("students_no_hundreds.csv")
	if err != nil {
		t.Fatal(err)
	}
	if len(CountStudentsParallel(students, 3)) != 0 {
		t.Fatal("expected empty result")
	}
}

func TestInvalidScore(t *testing.T) {
	if _, err := parseExams("Физика:101"); err == nil {
		t.Fatal("expected invalid score")
	}
}
