FLAGS ?= -O2 

.PHONY: all task1 task2 task3 clean
all: task1 task2 task3

task1 task2 task3:
	$(CXX) -std=c++20 $(FLAGS) -pthread $@/*.cpp -o $@/code

clean:
	rm -f task1/code task2/code task3/code