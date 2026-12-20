#pragma once

#include <vector>

using Resources = std::vector<long long>;
using Matrix = std::vector<Resources>;

enum class RequestResult { Granted, ExceedsNeed, Wait, Unsafe };

struct Banker {
    Resources available;
    Matrix allocation;
    Matrix need;

    bool isSafe(std::vector<int>& order) const;
    RequestResult request(int process, const Resources& amount, std::vector<int>& order);
};
