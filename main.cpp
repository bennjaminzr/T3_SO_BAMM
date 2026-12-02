#include <iostream>

#include "params.hpp"

int main(int argc, char** argv) {
    Params params;
    if (!readParams(argc, argv, params)) return 1;

    std::cout << "Disco: " << params.diskMB << " MB, bloque: " << params.blockKB << " KB ("
              << params.diskMB * 1024 / params.blockKB << " bloques)\n"
              << "Mecanismo: " << mechanismName(params.mechanism) << "\n"
              << "Archivos: " << params.minFileKB << " a " << params.maxFileKB << " KB\n";
    return 0;
}
