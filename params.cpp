#include "params.hpp"

#include <cctype>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>

namespace {

const std::size_t MAX_DISK_MB = 65536;
const std::size_t MAX_BLOCKS = 4194304;
const double MAX_SPEED = 1000.0;

std::string trim(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    const std::size_t last = text.find_last_not_of(" \t\r");
    return text.substr(first, last - first + 1);
}

std::string toLower(std::string text) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

bool parseUnsigned(const std::string& text, std::size_t& value) {
    const std::string digits = trim(text);
    if (digits.empty() || digits.size() > 12) return false;
    for (char c : digits) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    value = static_cast<std::size_t>(std::stoull(digits));
    return true;
}

bool askNumber(const std::string& prompt,
               const std::function<std::string(std::size_t)>& check,
               std::size_t& out) {
    std::string line;
    while (true) {
        std::cout << prompt << std::flush;
        if (!std::getline(std::cin, line)) return false;
        std::size_t value = 0;
        if (!parseUnsigned(line, value)) {
            std::cout << "  Valor inválido: ingresa un número entero positivo.\n";
            continue;
        }
        if (value == 0) {
            std::cout << "  El valor debe ser mayor que 0.\n";
            continue;
        }
        const std::string error = check(value);
        if (!error.empty()) {
            std::cout << "  " << error << "\n";
            continue;
        }
        out = value;
        return true;
    }
}

bool askMechanism(Mechanism& out) {
    std::string line;
    while (true) {
        std::cout << "Mecanismo de asignación (contigua, enlazada, indexada): " << std::flush;
        if (!std::getline(std::cin, line)) return false;
        const std::string text = toLower(trim(line));
        if (text == "contigua") {
            out = Mechanism::Contiguous;
            return true;
        }
        if (text == "enlazada") {
            out = Mechanism::Linked;
            return true;
        }
        if (text == "indexada") {
            out = Mechanism::Indexed;
            return true;
        }
        std::cout << "  Mecanismo inválido: usa contigua, enlazada o indexada.\n";
    }
}

bool parseOptions(int argc, char** argv, Params& params) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--speed" && i + 1 < argc) {
            char* end = nullptr;
            const double value = std::strtod(argv[++i], &end);
            if (*end != '\0' || !(value > 0.0) || value > MAX_SPEED) {
                std::cerr << "--speed debe ser un número en (0, " << MAX_SPEED << "].\n";
                return false;
            }
            params.speed = value;
        } else if (arg == "--seed" && i + 1 < argc) {
            std::size_t value = 0;
            if (!parseUnsigned(argv[++i], value) || value > 4294967295ULL) {
                std::cerr << "--seed debe ser un entero entre 0 y 4294967295.\n";
                return false;
            }
            params.seed = static_cast<unsigned>(value);
        } else {
            std::cerr << "Uso: " << argv[0] << " [--speed N] [--seed N]\n";
            return false;
        }
    }
    return true;
}

}

const char* mechanismName(Mechanism mechanism) {
    switch (mechanism) {
        case Mechanism::Contiguous: return "contigua";
        case Mechanism::Linked: return "enlazada";
        case Mechanism::Indexed: return "indexada";
    }
    return "";
}

bool readParams(int argc, char** argv, Params& params) {
    if (!parseOptions(argc, argv, params)) return false;

    bool ok = askNumber(
        "Tamaño del disco (MB): ",
        [](std::size_t v) -> std::string {
            if (v > MAX_DISK_MB) return "El disco no puede superar " + std::to_string(MAX_DISK_MB) + " MB.";
            return "";
        },
        params.diskMB);
    if (!ok) {
        std::cerr << "\nEntrada finalizada antes de completar los parámetros.\n";
        return false;
    }

    const std::size_t diskKB = params.diskMB * 1024;

    ok = askNumber(
        "Tamaño de bloque (KB): ",
        [diskKB](std::size_t v) -> std::string {
            if (v > diskKB) return "El bloque no puede ser más grande que el disco (" + std::to_string(diskKB) + " KB).";
            if (diskKB % v != 0) return "El bloque debe dividir exactamente el disco (" + std::to_string(diskKB) + " KB).";
            if (diskKB / v > MAX_BLOCKS) return "El disco tendría más de " + std::to_string(MAX_BLOCKS) + " bloques; usa un bloque más grande.";
            return "";
        },
        params.blockKB);
    if (!ok) {
        std::cerr << "\nEntrada finalizada antes de completar los parámetros.\n";
        return false;
    }

    if (!askMechanism(params.mechanism)) {
        std::cerr << "\nEntrada finalizada antes de completar los parámetros.\n";
        return false;
    }

    ok = askNumber(
        "Tamaño mínimo de archivo (KB): ",
        [diskKB](std::size_t v) -> std::string {
            if (v > diskKB) return "El mínimo no puede superar el disco (" + std::to_string(diskKB) + " KB).";
            return "";
        },
        params.minFileKB);
    if (!ok) {
        std::cerr << "\nEntrada finalizada antes de completar los parámetros.\n";
        return false;
    }

    const std::size_t minFileKB = params.minFileKB;
    ok = askNumber(
        "Tamaño máximo de archivo (KB): ",
        [diskKB, minFileKB](std::size_t v) -> std::string {
            if (v < minFileKB) return "El máximo no puede ser menor que el mínimo (" + std::to_string(minFileKB) + " KB).";
            if (v > diskKB) return "El máximo no puede superar el disco (" + std::to_string(diskKB) + " KB).";
            return "";
        },
        params.maxFileKB);
    if (!ok) {
        std::cerr << "\nEntrada finalizada antes de completar los parámetros.\n";
        return false;
    }

    return true;
}
