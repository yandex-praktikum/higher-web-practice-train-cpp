#include "sorting_reporter.h"
#include "sorting_hill.h"

#include <iostream> 
#include <algorithm> 

using namespace std::literals;

SortingReporterImpl::~SortingReporterImpl() {}

void SortingReporterImpl::StartShift(const SortingHill& sorting_hill) {
    std::cout << "Начало рабочей смены"s << std::endl;
    std::cout << "Очередь вагонов: "s << sorting_hill.GetNumberOfWagBuffer() << std::endl;
}

void SortingReporterImpl::EndShift(const SortingHill& sorting_hill) {
    std::cout << "Рабочая смена окончена"s << std::endl;
    std::cout << std::endl;
    std::cout << "===== ОТЧЁТ О СМЕНЕ ====="s << std::endl;

    std::cout << "Подготовлено путей:                    "s << prepared_paths_ << std::endl;
    std::cout << "Запланировано поездов:                 "s << planned_trains_ << std::endl;
    std::cout << "Прибыло локомотивов:                   "s << arrived_locos_ << std::endl;
    std::cout << "Обработано вагонов (с повторами):      "s << processed_wagons_ << std::endl;
    std::cout << "Отправлено поездов:                    "s << sent_trains_ << std::endl;
    std::cout << "Осталось вагонов в буфере:             "s << sorting_hill.GetNumberOfWagBuffer() << std::endl;

    std::cout << "Макс. заполнение кольца:               "s << max_ring_size_ << std::endl;

    std::cout << "Пропущено вагонов (Г):                 "s << skipped_freight_ << std::endl;
    std::cout << "Пропущено вагонов (Л):                 "s << skipped_pass_ << std::endl;
    std::cout << "Пропущено вагонов (О):                 "s << skipped_danger_ << std::endl;
    std::cout << "Пропущено вагонов (П):                 "s << skipped_empty_ << std::endl;

    std::cout << "=========================="s << std::endl;
}

void SortingReporterImpl::PreparePath(SortingHill&, OperationInfo& op) {
    if (op.path_prepared) {
        ++prepared_paths_;
    }
}

void SortingReporterImpl::AllocatePathForTrain(SortingHill&, OperationInfo& op) {
    if (op.train_planned) {
        ++planned_trains_;
    }
}

void SortingReporterImpl::HandleLocomotive(SortingHill&, const Locomotive&, OperationInfo& op) {
    ++arrived_locos_;
}

void SortingReporterImpl::HandleWagon(SortingHill&, const Wagon&, OperationInfo& op) {
    ++processed_wagons_;

    if (!op.wagon_sent_to_ring) {
        return;
    }

    max_ring_size_ = std::max(max_ring_size_, op.ring_size_after_event);
    
    switch (op.wagon_type) {
        case WagonType::kFreight:
            ++skipped_freight_;
            break;
        case WagonType::kPass:
            ++skipped_pass_;
            break;
        case WagonType::kDanger:
            ++skipped_danger_;
            break;
        case WagonType::kEmpty:
            ++skipped_empty_;
            break;
        default:
            break;
    }
}

void SortingReporterImpl::SendTrain(SortingHill&, OperationInfo& op) {
    if (op.train_sent) {
        ++sent_trains_;
    }
}