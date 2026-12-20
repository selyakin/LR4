#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

threads=4
iterations=2000
rounds=100
while (( $# )); do
    case "$1" in
        --threads) threads="${2:?Укажите число участников}" ;;
        --iterations) iterations="${2:?Укажите число символов}" ;;
        --barrier-rounds) rounds="${2:?Укажите число фаз}" ;;
        -h|--help)
            echo "bash run.sh [--threads 4] [--iterations 2000] [--barrier-rounds 100]"
            exit 0 ;;
        *) echo "Неизвестный параметр: $1" >&2; exit 1 ;;
    esac
    shift 2
done

mkdir -p workers
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I../CPP/task1 \
    worker.cpp ../CPP/task1/benchmark.cpp ../CPP/task1/locks.cpp -o workers/CPP

# Go требует, чтобы все файлы одного пакета находились в одной папке.
tmp=$(mktemp -d)
trap 'rm -f "$tmp"/{worker,benchmark,barrier,locks}.go; rmdir "$tmp"' EXIT
cp worker.go ../GO/task1/{benchmark,barrier,locks}.go "$tmp/"
go build -o workers/Go "$tmp"/{worker,benchmark,barrier,locks}.go

dotnet run --project Task1.csproj -c Release -- "$threads" "$iterations" "$rounds"
