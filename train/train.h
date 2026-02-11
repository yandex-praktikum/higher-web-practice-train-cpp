#pragma once

#include "common.h"


class Train {
public:
    Train(int number, TrainType type)
        : number_(number),
          train_type_(type),
          locomotive_(std::nullopt),
          wagons_() 
    {}

    bool HasLocomotive() const {
        return locomotive_.has_value();
    }

    bool IsEmpty() const {
        return wagons_.empty();
    }

    TrainType GetType() const { 
        return train_type_; 
    }

    int GetNumber() const {
        return number_;
    }

    std::string GetTypeLetter() const {
        if (wagons_.empty()) {
            return "П";
        }

        switch (train_type_) {
            case TrainType::kFreight: 
                return "Г";
            case TrainType::kPass:    
                return "Л";
            case TrainType::kDanger:  
                return "О";
            default: 
                return "?";
        }
    }

    void AttachLocomotive(const Locomotive& loco) {
        locomotive_ = loco;
    }

    size_t Capacity() const {
        if (!locomotive_.has_value()) {
            return 0;
        }

        switch (locomotive_->loco_type) {
            case LocoType::kElectro16: 
                return 16;
            case LocoType::kElectro32: 
                return 32;
            case LocoType::kDiesel24: 
                return 24;
            case LocoType::kDiesel64:  
                return 64;
            default:                   
                return 0;
        }
    }

    bool TryAddWagon(const Wagon& w) {
        if (!HasLocomotive() || WagonCount() >= Capacity() || !IsWagonCompatible(w)) {
            return false;
        }
        EnsureTypeFromFirstWagon(w);
        wagons_.push_back(w);
        return true;
    }

    void EnsureTypeFromFirstWagon(const Wagon& w) {
        if (IsEmpty()) {
            switch (w.wagon_type) {
                case WagonType::kFreight: 
                    train_type_ = TrainType::kFreight; 
                    break;
                case WagonType::kPass:   
                    train_type_ = TrainType::kPass;  
                    break;
                case WagonType::kDanger: 
                    train_type_ = TrainType::kDanger; 
                        break;
                case WagonType::kEmpty:
                default:
                    break;
            }
        }
    }

    bool IsWagonCompatible(const Wagon& w) const {
    // если поезд пуст — совместим (тип задастся первым вагоном)
        if (IsEmpty()) {
            return true;
        }

        switch (train_type_) {
            case TrainType::kFreight: 
                return w.wagon_type == WagonType::kFreight;
            case TrainType::kPass:    
                return w.wagon_type == WagonType::kPass;
            case TrainType::kDanger:  
                return w.wagon_type == WagonType::kDanger;
            default:                  
                return false;
        }
    }

	size_t WagonCount() const {
        return wagons_.size();
    }

private:
    int number_;
    TrainType train_type_;
    std::optional<Locomotive> locomotive_;
    std::vector<Wagon> wagons_;
};