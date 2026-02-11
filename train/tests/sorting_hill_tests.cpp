#include "sorting_hill.h"
#include "handler_interface.h"

#include <gtest/gtest.h>

class NullHandler final : public SortingHandler {
public:
    void StartShift(const SortingHill&) override {}
    void EndShift(const SortingHill&) override {}
    void PreparePath(SortingHill& sorting_hill, OperationInfo&) override {
        sorting_hill.TryPrepareOnePath();
    }

    void AllocatePathForTrain(SortingHill& sorting_hill, OperationInfo&) override {
        sorting_hill.TryAllocateTrainToPreparedPath();
    }

    void HandleLocomotive(SortingHill& sorting_hill, const Locomotive& locomotive , OperationInfo&) override {
        sorting_hill.TryAttachLocomotiveToAnyTrain(locomotive);
    }

    void HandleWagon(SortingHill& sorting_hill, const Wagon& w, OperationInfo&) override {
        if (!sorting_hill.TryPlaceWagon(w)) {
            sorting_hill.PushWagonToRing(w);
        }
    }

    void SendTrain(SortingHill& sorting_hill, OperationInfo&) override {
        sorting_hill.TrySendOneReadyTrain();
    }
};

TEST(SortingHill, HandleEvent_UnknownEvent_DoesNotThrow) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(2, std::move(handlers)); 

    hill.AddWagon(Wagon{1, WagonType::kFreight});
    EXPECT_EQ(hill.GetNumberOfWagBuffer(), 1u);

    const auto bad_event = static_cast<EventType>(123456);

    EXPECT_NO_THROW(hill.HandleEvent(bad_event));
    EXPECT_EQ(hill.GetNumberOfWagBuffer(), 1u);
}

TEST(SortingHill, CheckEvent_WagonArrived_DependsOnBuffer) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(1, std::move(handlers));

    // буфер пуст — событие недопустимо
    EXPECT_FALSE(hill.CheckEvent(EventType::kWagonArrived));

    // добавили вагон — событие допустимо
    hill.AddWagon(Wagon{1, WagonType::kFreight});
    EXPECT_TRUE(hill.CheckEvent(EventType::kWagonArrived));

    // обработали вагон — буфер снова пуст
    hill.HandleEvent(EventType::kWagonArrived);
    EXPECT_FALSE(hill.CheckEvent(EventType::kWagonArrived));
}

TEST(SortingHill, CheckEvent_ShiftEvents_AlwaysAllowed) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(2, std::move(handlers));
    EXPECT_TRUE(hill.CheckEvent(EventType::kShiftStarted));
    EXPECT_TRUE(hill.CheckEvent(EventType::kShiftEnded));
}

TEST(SortingHill, PreparePath_ConsumesFreePaths) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(2, std::move(handlers));

    EXPECT_TRUE(hill.CheckEvent(EventType::kPreparePath));
    hill.HandleEvent(EventType::kPreparePath);

    EXPECT_TRUE(hill.CheckEvent(EventType::kPreparePath));
    hill.HandleEvent(EventType::kPreparePath);

    EXPECT_FALSE(hill.CheckEvent(EventType::kPreparePath));
}

TEST(SortingHill, TrainPlanned_AssignsTrainToPreparedPath) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(2, std::move(handlers));
    EXPECT_TRUE(hill.CheckEvent(EventType::kPreparePath));

    hill.HandleEvent(EventType::kPreparePath);
    EXPECT_TRUE(hill.CheckEvent(EventType::kTrainPlanned));

    hill.HandleEvent(EventType::kTrainPlanned);
	EXPECT_EQ(hill.GetOccupiedPathCount(), 1u);
	EXPECT_EQ(hill.GetReservedPathCount(), 0u);
}

TEST(SortingHill, LocoArrived_AttachesToOccupiedTrain) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(1, std::move(handlers));

    // Подготовили путь и запланировали поезд -> путь стал Occupied, поезд без локомотива
    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kTrainPlanned);

    EXPECT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 1u);
    EXPECT_TRUE(hill.CheckEvent(EventType::kLocoArrived));
    EXPECT_TRUE(hill.TryAttachLocomotiveToAnyTrain(Locomotive{LocoType::kElectro16}));
    EXPECT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 0u);
    EXPECT_FALSE(hill.CheckEvent(EventType::kLocoArrived));
}

TEST(SortingHill, WagonArrived_GoesToRing_WhenNoTrainWithLocomotive) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(1, std::move(handlers));

    // Есть поезд на пути, но без локомотива
    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kTrainPlanned);
    EXPECT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 1u);

    // Кладём вагон в буфер и обрабатываем событие
    hill.AddWagon(Wagon{1, WagonType::kFreight});
    hill.HandleEvent(EventType::kWagonArrived);

    EXPECT_EQ(hill.GetRingSize(), 1u);
    EXPECT_EQ(hill.GetMaxRingSize(), 1u);
}

TEST(SortingHill, WagonArrived_GoesToTrain_WhenLocomotivePresent) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(1, std::move(handlers));

    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kTrainPlanned);

    // Прицепляем локомотив детерминированно
    EXPECT_TRUE(hill.TryAttachLocomotiveToAnyTrain(Locomotive{LocoType::kElectro16}));
    EXPECT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 0u);

    hill.AddWagon(Wagon{1, WagonType::kFreight});
    hill.HandleEvent(EventType::kWagonArrived);

    EXPECT_EQ(hill.GetRingSize(), 0u);
    EXPECT_EQ(hill.GetTotalWagonsOnPaths(), 1u);
}

TEST(SortingHill, TrainReady_SendsTrain_WhenFull) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(1, std::move(handlers));

    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kTrainPlanned);
    hill.HandleEvent(EventType::kLocoArrived); 

    // Заполняем поезд до Capacity (для Electro16 = 16)
    for (int i = 0; i < 16; ++i) {
        hill.AddWagon(Wagon{i, WagonType::kFreight});
        hill.HandleEvent(EventType::kWagonArrived);
    }
    EXPECT_EQ(hill.GetTotalWagonsOnPaths(), 16u);
    EXPECT_TRUE(hill.CheckEvent(EventType::kTrainReady));

    hill.HandleEvent(EventType::kTrainReady);

    EXPECT_EQ(hill.GetOccupiedPathCount(), 0u);
    EXPECT_EQ(hill.GetFreePathCount(), 1u);
}

TEST(SortingHill, TrainReady_SendsTrain_WhenBufferEmpty) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(1, std::move(handlers));

    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kTrainPlanned);

    EXPECT_TRUE(hill.TryAttachLocomotiveToAnyTrain(Locomotive{LocoType::kElectro16}));

    // Добавили 1 вагон -> поезд не полный
    hill.AddWagon(Wagon{1, WagonType::kFreight});
    hill.HandleEvent(EventType::kWagonArrived);

    // Буфер пуст, поезд не пуст -> можно отправлять
    EXPECT_FALSE(hill.IsWagonBuffer());
    EXPECT_TRUE(hill.CheckEvent(EventType::kTrainReady));

    hill.HandleEvent(EventType::kTrainReady);

    EXPECT_EQ(hill.GetOccupiedPathCount(), 0u);
    EXPECT_EQ(hill.GetFreePathCount(), 1u);
}

TEST(SortingHill, FormatTrainNumber_Basic) {
    SortingHill hill(1, {});
    Train train(1, TrainType::kFreight);

    EXPECT_EQ(hill.FormatTrainNumber(train), "0001П");
}

TEST(SortingHill, ShiftEnded_ReleasesOnlyTrainsWithLocomotive) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(2, std::move(handlers));

    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kPreparePath);

    hill.HandleEvent(EventType::kTrainPlanned);
    hill.HandleEvent(EventType::kTrainPlanned);

    EXPECT_EQ(hill.GetOccupiedPathCount(), 2u);
    EXPECT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 2u);

    EXPECT_TRUE(hill.TryAttachLocomotiveToAnyTrain(Locomotive{LocoType::kElectro16}));
    EXPECT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 1u);

    hill.HandleEvent(EventType::kShiftEnded);

    EXPECT_EQ(hill.GetFreePathCount(), 1u);
    EXPECT_EQ(hill.GetOccupiedPathCount(), 1u);
    EXPECT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 1u);
}

TEST(SortingHill, LocoArrived_AttachesToSmallestTrainNumberWithoutLoco) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(2, std::move(handlers));

    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kPreparePath);

    hill.HandleEvent(EventType::kTrainPlanned);
    hill.HandleEvent(EventType::kTrainPlanned);

    ASSERT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 2u);

    ASSERT_TRUE(hill.TryAttachLocomotiveToAnyTrain(Locomotive{LocoType::kElectro16}));
    ASSERT_EQ(hill.GetOccupiedTrainsWithoutLocoCount(), 1u);

    bool train1_has_loco = false;
    bool train2_has_loco = false;

    for (const auto& p : hill.GetPaths()) {
        if (!p.IsOccupied()) continue;
        const auto& t = p.GetTrain();
        if (!t.has_value()) continue;

        if (t->GetNumber() == 1) train1_has_loco = t->HasLocomotive();
        if (t->GetNumber() == 2) train2_has_loco = t->HasLocomotive();
    }

    EXPECT_TRUE(train1_has_loco);
    EXPECT_FALSE(train2_has_loco);
}

TEST(SortingHill, ShiftStarted_ResetsTrainIndex_NumberingStartsFromOne) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());

    SortingHill hill(1, std::move(handlers));

    // 1-я смена: планируем поезд -> номер 1
    hill.HandleEvent(EventType::kShiftStarted);
    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kTrainPlanned);

    auto nums1 = hill.GetOccupiedTrainNumbers();
    ASSERT_EQ(nums1.size(), 1u);
    EXPECT_EQ(nums1[0], 1);

    EXPECT_TRUE(hill.TryAttachLocomotiveToAnyTrain(Locomotive{LocoType::kElectro16}));
    hill.HandleEvent(EventType::kShiftEnded);
    EXPECT_EQ(hill.GetOccupiedTrainNumbers().size(), 0u);

    // 2-я смена: снова планируем поезд -> снова номер 1
    hill.HandleEvent(EventType::kShiftStarted);
    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kTrainPlanned);

    auto nums2 = hill.GetOccupiedTrainNumbers();
    ASSERT_EQ(nums2.size(), 1u);
    EXPECT_EQ(nums2[0], 1);
}

TEST(SortingHill, WagonsGoToSmallestTrainNumberWithLocoAndSpace) {
    std::vector<std::unique_ptr<SortingHandler>> handlers;
    handlers.push_back(std::make_unique<NullHandler>());
    SortingHill hill(2, std::move(handlers));

    // Подготовили 2 пути, запланировали 2 поезда -> номера 1 и 2
    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kPreparePath);
    hill.HandleEvent(EventType::kTrainPlanned);
    hill.HandleEvent(EventType::kTrainPlanned);

    EXPECT_TRUE(hill.TryAttachLocomotiveToAnyTrain(Locomotive{LocoType::kElectro16}));
    EXPECT_TRUE(hill.TryAttachLocomotiveToAnyTrain(Locomotive{LocoType::kElectro16}));

    // Закидываем 3 грузовых вагона из общей очереди
    hill.AddWagon(Wagon{1, WagonType::kFreight});
    hill.HandleEvent(EventType::kWagonArrived);
    hill.AddWagon(Wagon{2, WagonType::kFreight});
    hill.HandleEvent(EventType::kWagonArrived);
    hill.AddWagon(Wagon{3, WagonType::kFreight});
    hill.HandleEvent(EventType::kWagonArrived);

    // все 3 должны лечь в поезд №1 (пока он не заполнен)
    const auto& paths = hill.GetPaths();

    size_t wagons_train1 = 0;
    size_t wagons_train2 = 0;

    for (const auto& p : paths) {
        if (!p.IsOccupied() || !p.GetTrain().has_value()) continue;
        const auto& t = *p.GetTrain();
        if (t.GetNumber() == 1) wagons_train1 = t.WagonCount();
        if (t.GetNumber() == 2) wagons_train2 = t.WagonCount();
    }

    EXPECT_EQ(wagons_train1, 3u);
    EXPECT_EQ(wagons_train2, 0u);
}