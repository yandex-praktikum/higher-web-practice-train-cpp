#include "sorting_operator.h"

SortingOperatorImpl::~SortingOperatorImpl() {}

void SortingOperatorImpl::StartShift(const SortingHill&) {}

void SortingOperatorImpl::EndShift(const SortingHill&) {}

void SortingOperatorImpl::PreparePath(SortingHill& sorting_hill, OperationInfo& operation_info) {
    operation_info.path_prepared = sorting_hill.TryPrepareOnePath();
}

void SortingOperatorImpl::AllocatePathForTrain(SortingHill& sorting_hill, OperationInfo& operation_info) {
    operation_info.train_planned = sorting_hill.TryAllocateTrainToPreparedPath();
}

void SortingOperatorImpl::HandleLocomotive(SortingHill& sorting_hill, const Locomotive& locomotive, OperationInfo& operation_info) {
    operation_info.loco_arrived = true;
    operation_info.loco_attached = sorting_hill.TryAttachLocomotiveToAnyTrain(locomotive);
    operation_info.wagons_moved_from_ring = 0;
    if (operation_info.loco_attached) {
        operation_info.wagons_moved_from_ring = sorting_hill.MoveWagonsFromRingToTrainOnce();
    }
    operation_info.ring_size_after_event = sorting_hill.GetRingSize();
}

void SortingOperatorImpl::HandleWagon(SortingHill& sorting_hill, const Wagon& wagon, OperationInfo& operation_info) {
    operation_info.wagon_arrived = true;
    operation_info.wagon_type = wagon.wagon_type;

    if (sorting_hill.TryPlaceWagon(wagon)) {
        operation_info.wagon_placed_to_train = true;
    } else {
        sorting_hill.PushWagonToRing(wagon);
        operation_info.wagon_sent_to_ring = true;
    }
    operation_info.ring_size_after_event = sorting_hill.GetRingSize();
}

void SortingOperatorImpl::SendTrain(SortingHill& sorting_hill, OperationInfo& operation_info) {
    operation_info.train_sent = sorting_hill.TrySendOneReadyTrain();
}
