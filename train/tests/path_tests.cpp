#include <gtest/gtest.h>

#include "path.h"
#include "train.h"

TEST(Path, Constructed_IsFree_AndHasNoTrain) {
    Path path(1);

    EXPECT_TRUE(path.IsFree());
    EXPECT_FALSE(path.GetTrain().has_value());
    EXPECT_EQ(path.GetId(), 1u);
}

TEST(Path, Prepare_MovesFreeToReserved) {
    Path path(1);

    EXPECT_TRUE(path.Prepare());
    EXPECT_TRUE(path.IsReserved());

    // повторно подготовить нельзя
    EXPECT_FALSE(path.Prepare());
    EXPECT_TRUE(path.IsReserved());
}

TEST(Path, AssignTrain_RequiresReserved) {
    Path path(1);
    Train train(1, TrainType::kFreight);

    // нельзя поставить поезд на свободный путь
    EXPECT_FALSE(path.AssignTrain(train));
    EXPECT_TRUE(path.IsFree());
    EXPECT_FALSE(path.GetTrain().has_value());

    // готовим путь -> можно ставить
    EXPECT_TRUE(path.Prepare());
    EXPECT_TRUE(path.AssignTrain(train));

    EXPECT_TRUE(path.IsOccupied());
    EXPECT_TRUE(path.GetTrain().has_value());
}

TEST(Path, Clear_RequiresOccupied) {
    Path path(1);

    // свободный очищать нельзя
    EXPECT_FALSE(path.Clear());
    EXPECT_TRUE(path.IsFree());

    // reserved очищать нельзя
    EXPECT_TRUE(path.Prepare());
    EXPECT_FALSE(path.Clear());
    EXPECT_TRUE(path.IsReserved());

    // occupied очищать можно
    Train train(1, TrainType::kDanger);
    EXPECT_TRUE(path.AssignTrain(train));
    EXPECT_TRUE(path.IsOccupied());

    EXPECT_TRUE(path.Clear());
    EXPECT_TRUE(path.IsFree());
    EXPECT_FALSE(path.GetTrain().has_value());
}

TEST(Path, AssignTrain_Twice_IsRejected) {
    Path path(1);
    Train t1(1, TrainType::kFreight);
    Train t2(2, TrainType::kPass);

    EXPECT_TRUE(path.Prepare());
    EXPECT_TRUE(path.AssignTrain(t1));
    EXPECT_TRUE(path.IsOccupied());

    // второй поезд на занятый путь нельзя
    EXPECT_FALSE(path.AssignTrain(t2));
    EXPECT_TRUE(path.IsOccupied());
}