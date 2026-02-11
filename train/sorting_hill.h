#pragma once

#include "handler_interface.h"
#include "enums.h"
#include "common.h"
#include "path.h"

#include <memory>
#include <queue>
#include <deque>

class SortingHill {
public:
    explicit SortingHill(size_t number_of_paths, std::vector<std::unique_ptr<SortingHandler>> handlers);

    bool CheckEvent(EventType event) const;
    void HandleEvent(EventType event);

    void AddWagon(Wagon wagon);

    bool IsWagonBuffer() const;
    size_t GetNumberOfWagBuffer() const;

    size_t GetNumberOfPaths() const;

    size_t GetFreePathCount() const;
    size_t GetReservedPathCount() const;
    size_t GetOccupiedPathCount() const;

    bool TryPrepareOnePath();
    bool TryAllocateTrainToPreparedPath();

    size_t GetOccupiedTrainsWithoutLocoCount() const;
    bool TryAttachLocomotiveToAnyTrain(const Locomotive& loco);

    size_t GetOccupiedTrainsWithLocoAndFreeSpaceCount() const;
    bool TryPlaceWagon(const Wagon& w);

    size_t GetRingSize() const;
    size_t GetMaxRingSize() const;
    void PushWagonToRing(const Wagon& w);

    size_t GetTotalWagonsOnPaths() const;

    size_t GetSendableTrainCount() const;
    bool TrySendOneReadyTrain();

    std::string FormatTrainNumber(const Train& train) const;

    size_t MoveWagonsFromRingToTrainOnce();
    size_t ReleaseAllTrainsWithLocomotive();

    const std::vector<Path>& GetPaths() const { 
        return paths_; 
    }

    std::vector<int> GetOccupiedTrainNumbers() const;

private:
    std::vector<std::unique_ptr<SortingHandler>> handlers_;

    std::vector<Path> paths_;
    const size_t number_of_paths_;

    std::queue<Wagon> wagon_buffer_;
    std::deque<Wagon> ring_buffer_;

    int train_index_ = 1;
    size_t max_ring_size_ = 0;
private:
    void PopWagon();
};
