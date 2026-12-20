#pragma once

#include "banker.h"
#include <string>

struct Request {
    int process;
    Resources amount;
};

struct ScenarioConfig {
    Banker bank;
    std::vector<Request> requests;
};

bool loadScenario(const std::string& fileName, ScenarioConfig& config, std::string& error);
void runScenario(ScenarioConfig& config);
