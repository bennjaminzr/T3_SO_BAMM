#include "params.hpp"
#include "simulator.hpp"

int main(int argc, char** argv) {
    Params params;
    if (!readParams(argc, argv, params)) return 1;

    Simulator simulator(params);
    simulator.run();
    return 0;
}
