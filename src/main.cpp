
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <memory>

#include "buffer_pool.h"
#include "lru.h"
#include "clock.h"
#include "lru2.h"
#include "arc.h"

int main(int argc, char* argv[]) {

    if (argc != 4) {
        std::cerr << "Usage: sim <trace_file> <frames> <policy>\n";
        return 1;
    }

    std::string traceFile = argv[1];
    int frames = std::stoi(argv[2]);
    std::string policyName = argv[3];

    std::unique_ptr<Policy> policy;

    if (policyName == "lru") {
        policy = std::make_unique<LRU>();
    }
    else if (policyName == "clock") {
        policy = std::make_unique<Clock>(frames);
    }
    else if (policyName == "lru2") {
        policy = std::make_unique<LRU2>();
    }
    else if (policyName == "arc") {
        policy = std::make_unique<ARC>(frames);
    }
    else {
        std::cerr << "Policy not implemented yet\n";
        return 1;
    }

    BufferPool pool(frames, *policy);

    std::ifstream file(traceFile);

    if (!file.is_open()) {
        std::cerr << "Unable to open trace file\n";
        return 1;
    }

    std::string line;

    while (std::getline(file, line)) {

        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::istringstream input(line);

        int page;
        char operation;

        if (input >> page >> operation) {
            pool.Access(page, operation);
        }
    }

    Statistics stats = pool.GetStats();

    std::cout << policyName << ","
              << frames << ","
              << stats.hits << ","
              << stats.misses << ","
              << stats.evictions << ","
              << stats.writebacks << ","
              << std::fixed << std::setprecision(4)
              << pool.HitRatio() << "\n";

    return 0;
}
