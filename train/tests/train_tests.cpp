#include "train.h"

#include <gtest/gtest.h>

TEST(Train, Train_DefaultHasNoLocomotive) {
    Train train {1, TrainType::kFreight};
    EXPECT_FALSE(train.HasLocomotive());
    EXPECT_TRUE(train.IsEmpty());
}

TEST(Train, Train_AttachLocomotive_MakesItPresent) {
    Train train {1, TrainType::kFreight};
    EXPECT_FALSE(train.HasLocomotive());

    Locomotive loco{LocoType::kElectro16};
    train.AttachLocomotive(loco);
    EXPECT_TRUE(train.HasLocomotive());
}

TEST(Train, Train_Capacity_IsZeroWithoutLocomotive) {
    Train train {1, TrainType::kFreight};
    EXPECT_EQ(train.Capacity(), 0u);
}

TEST(Train, Train_Capacity_DependsOnLocoType) {
    Train train {1, TrainType::kFreight};
    Locomotive loco16{LocoType::kElectro16};
    train.AttachLocomotive(loco16);
    EXPECT_EQ(train.Capacity(), 16u);

    Locomotive loco32{LocoType::kElectro32};
    train.AttachLocomotive(loco32);
    EXPECT_EQ(train.Capacity(), 32u);

    Locomotive loco24{LocoType::kDiesel24};
    train.AttachLocomotive(loco24);
    EXPECT_EQ(train.Capacity(), 24u);

    Locomotive loco64{LocoType::kDiesel64};
    train.AttachLocomotive(loco64);
    EXPECT_EQ(train.Capacity(), 64u);
}

TEST(Train, Train_TryAddWagon_FailsWithoutLocomotive) {
    Train train {1, TrainType::kDanger};
    EXPECT_FALSE(train.TryAddWagon(Wagon{1, WagonType::kDanger}));
    EXPECT_EQ(train.WagonCount(), 0u);
}

TEST(Train, Train_TryAddWagon_RespectsCapacity) {
    Train train {1, TrainType::kDanger};
    Locomotive loco {LocoType::kDiesel24};
    train.AttachLocomotive(loco);

    for (size_t n = 0; n < train.Capacity(); ++n) {
        EXPECT_TRUE(train.TryAddWagon(Wagon{static_cast<int>(n), WagonType::kDanger}));
    }
    EXPECT_FALSE(train.TryAddWagon(Wagon{static_cast<int>(train.Capacity() + 1), WagonType::kDanger}));
    EXPECT_EQ(train.WagonCount(), train.Capacity());
}

TEST(Train, Train_TypeLetter_IsPWhenEmpty_AndMatchesFirstWagonType) {
    Train train{1, TrainType::kFreight};
    train.AttachLocomotive(Locomotive{LocoType::kElectro16});

    EXPECT_EQ(train.GetTypeLetter(), "П");

    EXPECT_TRUE(train.TryAddWagon(Wagon{10, WagonType::kPass}));
    EXPECT_EQ(train.GetTypeLetter(), "Л");

    EXPECT_FALSE(train.TryAddWagon(Wagon{11, WagonType::kDanger}));
    EXPECT_EQ(train.GetTypeLetter(), "Л");
    EXPECT_EQ(train.WagonCount(), 1u);
}