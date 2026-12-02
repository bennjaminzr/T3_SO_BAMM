#include <iostream>

#include "allocator.hpp"
#include "disk.hpp"
#include "params.hpp"

int main(int argc, char** argv) {
    Params params;
    if (!readParams(argc, argv, params)) return 1;

    Disk disk(params.diskMB, params.blockKB);
    std::cout << "Disco: " << params.diskMB << " MB, bloque: " << params.blockKB << " KB ("
              << disk.totalBlocks() << " bloques, " << disk.freeBlocks() << " libres)\n"
              << "Mecanismo: " << mechanismName(params.mechanism) << "\n"
              << "Archivos: " << params.minFileKB << " a " << params.maxFileKB << " KB\n";
    return 0;
}
