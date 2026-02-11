#include "sorting_hill.h"
#include "random.h"

#include <stdexcept>

SortingHill::SortingHill(size_t number_of_paths, std::vector<std::unique_ptr<SortingHandler>> handlers)
    : handlers_(std::move(handlers)),
      number_of_paths_(number_of_paths) 
{
    paths_.reserve(number_of_paths_);
    for (size_t i = 1; i <= number_of_paths_; ++i) {    
        paths_.emplace_back(i); 
    }
}

size_t SortingHill::GetNumberOfPaths() const {
    return number_of_paths_;
}

size_t SortingHill::GetNumberOfWagBuffer() const {
    return wagon_buffer_.size();
}

void SortingHill::AddWagon(Wagon wagon) {
    wagon_buffer_.push(wagon);
}

void SortingHill::PopWagon() {
    wagon_buffer_.pop();
}

bool SortingHill::IsWagonBuffer() const {
    return !wagon_buffer_.empty();
}

/* Проверка возможности события. */
bool SortingHill::CheckEvent(EventType event) const {
    switch (event) {
        case EventType::kShiftStarted: {
            return true;
        }    
        case EventType::kPreparePath: {
            /* Проверяем, что есть свободные пути. */
            return GetFreePathCount() > 0;
        }
        case EventType::kTrainPlanned: {
            /* Проверяем, что на назначенных путях нет поездов. */
            return GetReservedPathCount() > 0;
        }
        case EventType::kLocoArrived: {
            /* Проверяем, что у поезда нет локомотива. */
            return GetOccupiedTrainsWithoutLocoCount() > 0;
        }
        case EventType::kWagonArrived: {
            return IsWagonBuffer();
        }
        case EventType::kTrainReady: {
            /* Проверяем, что количество вагонов соответствует локомотиву или буфер вагонов пустой. */
            return GetSendableTrainCount() > 0;
        }
        case EventType::kShiftEnded: {
            return true;
        }
        default:
            return false;
    }
}

void SortingHill::HandleEvent(EventType event) {
    switch (event) {
        case EventType::kShiftStarted: {
            train_index_ = 1;
            max_ring_size_ = ring_buffer_.size();
            for (const auto& handler : handlers_) {
                handler->StartShift(*this);
            }
            break;
        }
        case EventType::kShiftEnded: {
            /* Освобождаем все пути. Отправляем локомотивы, даже без вагонов. */
            ReleaseAllTrainsWithLocomotive();
            for (const auto& handler : handlers_) {
                handler->EndShift(*this);
            }
            break;
        }
        case EventType::kWagonArrived: {
            if (!IsWagonBuffer()) {
                break;
            }
            const auto& wagon = wagon_buffer_.front();
            OperationInfo operation_info;
            for (const auto& handler : handlers_) {
                handler->HandleWagon(*this, wagon, operation_info);
            }
            PopWagon();
            break;
        }
        case EventType::kLocoArrived: {
            auto loco_type = RandomGen::GetRandomElem<LocoType>(kLocoType);
            Locomotive locomotive{loco_type};
            OperationInfo operation_info;
            for (const auto& handler : handlers_) {
                handler->HandleLocomotive(*this, locomotive, operation_info);
            }
            break;
        }
        case EventType::kTrainPlanned: {
            OperationInfo operation_info;
            for (const auto& handler : handlers_) {
                handler->AllocatePathForTrain(*this, operation_info);
            }
            break;
        }
        case EventType::kTrainReady: {
            OperationInfo operation_info;
            for (const auto& handler : handlers_) {
                handler->SendTrain(*this, operation_info);
            }
            break;
        }
        case EventType::kPreparePath: {
            OperationInfo operation_info;
            for (const auto& handler : handlers_) {
                handler->PreparePath(*this, operation_info);
            }
            break;
        }
        default: {}
    }
}

size_t SortingHill::GetFreePathCount() const {
    size_t cnt = 0;
    for (const auto& p : paths_) {
        if (p.IsFree()) {
            ++cnt;
        }
    }
    return cnt;
}

bool SortingHill::TryPrepareOnePath() {
    for (auto& p : paths_) {
        if (p.IsFree()) {
            return p.Prepare();
        }
    }
    return false;
}

size_t SortingHill::GetReservedPathCount() const {
    size_t cnt = 0;
    for (const auto& p : paths_) {
        if (p.IsReserved()) ++cnt;
    }
    return cnt;
}

size_t SortingHill::GetOccupiedPathCount() const {
    size_t cnt = 0;
    for (const auto& p : paths_) {
        if (p.IsOccupied()) ++cnt;
    }
    return cnt;
}

bool SortingHill::TryAllocateTrainToPreparedPath() {
    for (auto& p : paths_) {
        if (p.IsReserved()) {
            Train train(train_index_, TrainType::kFreight);
            if (p.AssignTrain(train)) {
                ++train_index_;
                return true;
            }
        }
    }
    return false;
}

size_t SortingHill::GetOccupiedTrainsWithoutLocoCount() const {
    size_t cnt = 0;
    for (const auto& p : paths_) {
        if (!p.IsOccupied()) {
            continue;
        }
        const auto& opt_train = p.GetTrain();
        if (!opt_train.has_value()) {
            continue;
        }
        if (!opt_train->HasLocomotive()) {
            ++cnt;
        }
    }
    return cnt;
}

bool SortingHill::TryAttachLocomotiveToAnyTrain(const Locomotive& loco) {
    Path* best_path = nullptr;
    int best_number = 0;

    for (auto& p : paths_) {
        if (!p.IsOccupied()) {
            continue;
        }

        auto& opt_train = p.GetTrainMutable();

        if (!opt_train.has_value()) {
            continue;
        }

        auto& t = *opt_train;

        if (t.HasLocomotive()) {
            continue;
        }

        if (best_path == nullptr || t.GetNumber() < best_number) {
            best_path = &p;
            best_number = t.GetNumber();
        }
    }

    if (best_path == nullptr) {
        return false;
    }

    best_path->GetTrainMutable()->AttachLocomotive(loco);
    return true;
}

size_t SortingHill::GetRingSize() const {
    return ring_buffer_.size();
}

size_t SortingHill::GetMaxRingSize() const {
    return max_ring_size_;
}

void SortingHill::PushWagonToRing(const Wagon& w) {
    ring_buffer_.push_back(w);
    if (ring_buffer_.size() > max_ring_size_) {
        max_ring_size_ = ring_buffer_.size();
    }
}

size_t SortingHill::GetOccupiedTrainsWithLocoAndFreeSpaceCount() const {
    size_t cnt = 0;
    for (const auto& p : paths_) {
        if (!p.IsOccupied()) continue;

        const auto& opt_train = p.GetTrain();
        if (!opt_train.has_value()) continue;

        const auto& train = *opt_train;
        if (!train.HasLocomotive()) continue;

        if (train.WagonCount() < train.Capacity()) {
            ++cnt;
        }
    }
    return cnt;
}

bool SortingHill::TryPlaceWagon(const Wagon& w) {
    Path* best_path = nullptr;
    int best_number = 0;

    for (auto& p : paths_) {
        if (!p.IsOccupied()) {
            continue;
        }

        auto& opt_train = p.GetTrainMutable();

        if (!opt_train.has_value()) {
            continue;
        }

        auto& t = *opt_train;
        if (!t.HasLocomotive()) {
            continue;
        }

        if (t.WagonCount() >= t.Capacity()) {
            continue;
        }

        Train copy = t;
        if (!copy.TryAddWagon(w)) {
            continue;
        }

        if (best_path == nullptr || t.GetNumber() < best_number) {
            best_path = &p;
            best_number = t.GetNumber();
        }
    }

    if (best_path == nullptr) {
        return false;
    }

    return best_path->GetTrainMutable()->TryAddWagon(w);
}

size_t SortingHill::GetTotalWagonsOnPaths() const {
    size_t total = 0;
    for (const auto& p : paths_) {
        if (!p.IsOccupied()) {
            continue;
        }

        const auto& t = p.GetTrain();
        
        if (!t.has_value()) {
            continue;
        }

        total += t->WagonCount();
    }
    return total;
}

size_t SortingHill::GetSendableTrainCount() const {
    size_t cnt = 0;
    for (const auto& p : paths_) {
        if (!p.IsOccupied()) continue;

        const auto& opt_train = p.GetTrain();
        if (!opt_train.has_value()) continue;

        const auto& t = *opt_train;
        if (!t.HasLocomotive()) continue;
        if (t.IsEmpty()) continue;

        const bool full = (t.WagonCount() >= t.Capacity());
        const bool buffer_empty = !IsWagonBuffer();

        if (full || buffer_empty) {
            ++cnt;
        }
    }
    return cnt;
}

bool SortingHill::TrySendOneReadyTrain() {
    for (auto& p : paths_) {
        if (!p.IsOccupied()) continue;

        auto& opt_train = p.GetTrainMutable();
        if (!opt_train.has_value()) continue;

        auto& t = *opt_train;
        if (!t.HasLocomotive()) continue;
        if (t.IsEmpty()) continue;

        const bool full = (t.WagonCount() >= t.Capacity());
        const bool buffer_empty = !IsWagonBuffer();

        if (full || buffer_empty) {
            // Отправили -> освобождаем путь
            p.Clear();
            return true;
        }
    }
    return false;
}

std::string SortingHill::FormatTrainNumber(const Train& train) const {
    std::string num = std::to_string(train.GetNumber());

    if (num.size() < 4) {
        num.insert(0, 4 - num.size(), '0');
    } else if (num.size() > 4) {
        num = num.substr(num.size() - 4);
    }

    return num + train.GetTypeLetter();
}

size_t SortingHill::MoveWagonsFromRingToTrainOnce() {
    if (ring_buffer_.empty()) {
        return 0;
    }
    if (GetOccupiedTrainsWithLocoAndFreeSpaceCount() == 0) {
        return 0;
    }

    const size_t limit = ring_buffer_.size();
    size_t moved = 0;

    for (size_t step = 0; step < limit; ++step) {
        Wagon w = ring_buffer_.front();
        ring_buffer_.pop_front();

        if (TryPlaceWagon(w)) {
            ++moved;
        } else {
            ring_buffer_.push_back(w);
        }

        if (GetOccupiedTrainsWithLocoAndFreeSpaceCount() == 0) {
            break;
        }
    }
    return moved;
}

size_t SortingHill::ReleaseAllTrainsWithLocomotive() {
    size_t released = 0;

    for (auto& p : paths_) {
        if (!p.IsOccupied()) {
             continue;
        }

        auto& train = p.GetTrainMutable();
        if (!train.has_value()) {
            continue;
        }

        if (!train->HasLocomotive()) {
            continue;
        }
        p.Clear();
        ++released;
    }

    return released;
}

std::vector<int> SortingHill::GetOccupiedTrainNumbers() const {
    std::vector<int> result;
    result.reserve(paths_.size());

    for (const auto& p : paths_) {
        if (!p.IsOccupied()) {
            continue;
        }
        const auto& opt_train = p.GetTrain();
        if (!opt_train.has_value()) {
            continue;
        }
        result.push_back(opt_train->GetNumber());
    }

    std::sort(result.begin(), result.end());

    return result;
}