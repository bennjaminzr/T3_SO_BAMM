#pragma once
#include <cstddef>

enum class Mechanism { Contiguous, Linked, Indexed };

struct Params {
    std::size_t diskMB = 0;
    std::size_t blockKB = 0;
    Mechanism mechanism = Mechanism::Contiguous;
    std::size_t minFileKB = 0;
    std::size_t maxFileKB = 0;
    double speed = 1.0;
    unsigned seed = 0;
};

const char* mechanismName(Mechanism mechanism);

bool readParams(int argc, char** argv, Params& params);
