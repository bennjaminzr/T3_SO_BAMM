#include "simulator.hpp"

#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "contiguous.hpp"
#include "indexed.hpp"
#include "linked.hpp"

namespace {

const double CREATE_PERIOD_SECONDS = 2.0;
const std::size_t MAX_BLOCKS_SHOWN = 8;

std::unique_ptr<Allocator> makeAllocator(Mechanism mechanism, Disk& disk) {
    switch (mechanism) {
        case Mechanism::Contiguous: return std::make_unique<ContiguousAllocator>(disk);
        case Mechanism::Linked: return std::make_unique<LinkedAllocator>(disk);
        case Mechanism::Indexed: return std::make_unique<IndexedAllocator>(disk);
    }
    return nullptr;
}

std::mt19937 makeGenerator(unsigned seed) {
    return std::mt19937(seed != 0 ? seed : std::random_device{}());
}

std::string blockList(const std::vector<std::size_t>& blocks) {
    std::ostringstream out;
    out << "[";
    const std::size_t shown = blocks.size() < MAX_BLOCKS_SHOWN ? blocks.size() : MAX_BLOCKS_SHOWN;
    for (std::size_t i = 0; i < shown; ++i) {
        if (i > 0) out << " ";
        out << blocks[i];
    }
    if (blocks.size() > shown) out << " ...";
    out << "]";
    return out.str();
}

std::string timeLabel(double seconds) {
    return "[t=" + std::to_string(static_cast<long>(seconds)) + "s]";
}

}

Simulator::Simulator(const Params& params)
    : params_(params),
      disk_(params.diskMB, params.blockKB),
      allocator_(makeAllocator(params.mechanism, disk_)),
      rng_(makeGenerator(params.seed)) {}

void Simulator::printHeader() const {
    std::cout << "\nDisco: " << params_.diskMB << " MB, bloque: " << params_.blockKB << " KB ("
              << disk_.totalBlocks() << " bloques)\n"
              << "Mecanismo: " << mechanismName(params_.mechanism) << "\n"
              << "Archivos: " << params_.minFileKB << " a " << params_.maxFileKB << " KB\n"
              << "Velocidad de simulación: x" << params_.speed << "\n\n";
}

void Simulator::periodicLoop(double firstTickSeconds, double periodSeconds,
                             const std::function<void(double)>& action) {
    std::unique_lock<std::mutex> lock(mutex_);
    for (std::size_t tickNumber = 0;; ++tickNumber) {
        const double tick = firstTickSeconds + static_cast<double>(tickNumber) * periodSeconds;
        const auto deadline =
            start_ + std::chrono::duration_cast<Clock::duration>(
                         std::chrono::duration<double>(tick / params_.speed));
        if (wake_.wait_until(lock, deadline, [this] { return finished_; })) return;
        action(tick);
    }
}

void Simulator::createFile(double tickSeconds) {
    std::uniform_int_distribution<std::size_t> pickSizeKB(params_.minFileKB, params_.maxFileKB);
    const std::size_t sizeKB = pickSizeKB(rng_);

    FileEntry file;
    file.id = nextFileId_;
    file.sizeBytes = sizeKB * 1024;

    const CreateStatus status = allocator_->create(file);
    if (status != CreateStatus::Ok) {
        std::cout << timeLabel(tickSeconds) << " NO SE PUEDE CREAR archivo " << file.id << " | "
                  << sizeKB << " KB | ";
        if (status == CreateStatus::NoSpace) {
            std::cout << "no hay espacio suficiente (bloques libres: " << disk_.freeBlocks() << ")\n";
        } else {
            std::cout << "hay " << disk_.freeBlocks()
                      << " bloques libres pero ningún hueco contiguo alcanza\n";
        }
        finished_ = true;
        wake_.notify_all();
        return;
    }

    ++nextFileId_;
    std::cout << timeLabel(tickSeconds) << " CREA archivo " << file.id << " | " << sizeKB << " KB | "
              << file.blocks.size() << " bloques " << blockList(file.blocks);
    if (!file.indexBlocks.empty()) {
        std::cout << " (+ " << file.indexBlocks.size() << " de índice " << blockList(file.indexBlocks)
                  << ")";
    }
    std::cout << "\n";
    files_.emplace(file.id, std::move(file));
}

void Simulator::run() {
    std::cout << std::unitbuf;
    printHeader();
    start_ = Clock::now();

    std::thread creator([this] {
        periodicLoop(CREATE_PERIOD_SECONDS, CREATE_PERIOD_SECONDS,
                     [this](double tick) { createFile(tick); });
    });
    creator.join();

    std::cout << "\nSimulación terminada.\n";
}
