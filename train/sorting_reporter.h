#pragma once

#include "handler_interface.h"
#include "enums.h"

class SortingReporterImpl : public SortingHandler {
public:
    ~SortingReporterImpl();

    void StartShift(const SortingHill& sorting_hill) override;
    void EndShift(const SortingHill& sorting_hill) override;
    void PreparePath(SortingHill& sorting_hill, OperationInfo& operation_info) override;
    void AllocatePathForTrain(SortingHill& sorting_hill, OperationInfo& operation_info) override;
    void HandleLocomotive(SortingHill& sorting_hill, const Locomotive& locomotive, OperationInfo& operation_info) override;
    void HandleWagon(SortingHill& sorting_hill, const Wagon& wagon, OperationInfo& operation_info) override;
    void SendTrain(SortingHill& sorting_hill, OperationInfo& operation_info) override;

    size_t GetPreparedPaths() const { 
        return prepared_paths_; 
    }

    size_t GetPlannedTrains() const { 
        return planned_trains_; 
    }

    size_t GetArrivedLocos() const { 
        return arrived_locos_; 
    }

    size_t GetProcessedWagons() const { 
        return processed_wagons_; 
    }

    size_t GetSentTrains() const { 
        return sent_trains_; 
    }

    size_t GetMaxRingSize() const { 
        return max_ring_size_; 
    }

    size_t GetSkippedFreight() const { 
        return skipped_freight_; 
    }

    size_t GetSkippedPass() const { 
        return skipped_pass_; 
    }

    size_t GetSkippedDanger() const { 
        return skipped_danger_; 
    }

    size_t GetSkippedEmpty() const { 
        return skipped_empty_; 
    }

private:
    size_t prepared_paths_ = 0;
    size_t planned_trains_ = 0;
    size_t arrived_locos_ = 0;
    size_t processed_wagons_ = 0;
    size_t sent_trains_ = 0;

    size_t max_ring_size_ = 0;

    // “пропущенные” = ушли на кольцо
    size_t skipped_freight_ = 0;
    size_t skipped_pass_ = 0;
    size_t skipped_danger_ = 0;
    size_t skipped_empty_ = 0; 
};
