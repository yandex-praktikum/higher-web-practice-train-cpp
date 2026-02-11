#pragma once

#include "train.h"

#include <cstddef>

class Path {
public:
    explicit Path(size_t path_id)
        : id_(path_id),
          state_(PathState::kFree),
          train_(std::nullopt) 
    {}

    size_t GetId() const { 
        return id_; 
    }

    PathState GetState() const { 
        return state_; 
    }

    bool IsFree() const { 
        return state_ == PathState::kFree; 
    }

    bool IsReserved() const { 
        return state_ == PathState::kReserved; 
    }

    bool IsOccupied() const { 
        return state_ == PathState::kOccupied; 
    }

    const std::optional<Train>& GetTrain() const { 
        return train_; 
    }

    std::optional<Train>& GetTrainMutable() { 
        return train_; 
    }

    // Free -> Reserved
    bool Prepare() {
        if (state_ != PathState::kFree) {
            return false;
        }
        state_ = PathState::kReserved;
        return true;
    }

    // Reserved -> Occupied
    bool AssignTrain(const Train& t) {
        if (state_ != PathState::kReserved) {
            return false;
        }
        train_ = t;
        state_ = PathState::kOccupied;
        return true;
    }

    // Occupied -> Free
    bool Clear() {
        if (state_ != PathState::kOccupied) {
            return false;
        }
        train_.reset();
        state_ = PathState::kFree;
        return true;
    }

    bool CancelReservation() {
        if (state_ != PathState::kReserved) {
            return false;
        }
        state_ = PathState::kFree;
        return true;
    }

private:
    size_t id_;
    PathState state_;
    std::optional<Train> train_;
};