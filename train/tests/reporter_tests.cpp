#include <gtest/gtest.h>

#include "sorting_reporter.h"
#include "sorting_hill.h"

TEST(Reporter, PreparePath_IncrementsOnlyOnSuccessFlag) {
    SortingReporterImpl rep;

    std::vector<std::unique_ptr<SortingHandler>> handlers;
    SortingHill hill(1, std::move(handlers));

    OperationInfo op1;
    op1.path_prepared = true;
    rep.PreparePath(hill, op1);
    EXPECT_EQ(rep.GetPreparedPaths(), 1u);

    OperationInfo op2;
    op2.path_prepared = false;
    rep.PreparePath(hill, op2);
    EXPECT_EQ(rep.GetPreparedPaths(), 1u);
}

TEST(Reporter, HandleWagon_TracksProcessedSkippedAndMaxRing) {
    SortingReporterImpl rep;

    std::vector<std::unique_ptr<SortingHandler>> handlers;
    SortingHill hill(1, std::move(handlers));

    OperationInfo op;
    op.wagon_arrived = true;
    op.wagon_sent_to_ring = true;
    op.wagon_type = WagonType::kDanger;
    op.ring_size_after_event = 5;

    rep.HandleWagon(hill, Wagon{123, WagonType::kDanger}, op);

    EXPECT_EQ(rep.GetProcessedWagons(), 1u);
    EXPECT_EQ(rep.GetSkippedDanger(), 1u);
    EXPECT_EQ(rep.GetMaxRingSize(), 5u);

    // если вагон прибыл, но НЕ ушёл на кольцо — skipped не растёт
    OperationInfo op2;
    op2.wagon_arrived = true;
    op2.wagon_sent_to_ring = false;
    op2.wagon_type = WagonType::kDanger;
    op2.ring_size_after_event = 999;

    rep.HandleWagon(hill, Wagon{124, WagonType::kDanger}, op2);

    EXPECT_EQ(rep.GetProcessedWagons(), 2u);
    EXPECT_EQ(rep.GetSkippedDanger(), 1u);
    EXPECT_EQ(rep.GetMaxRingSize(), 5u);
}

TEST(Reporter, CountsPlannedLocosAndSentTrains) {
    SortingReporterImpl rep;

    std::vector<std::unique_ptr<SortingHandler>> handlers;
    SortingHill hill(1, std::move(handlers));

    OperationInfo planned;
    planned.train_planned = true;
    rep.AllocatePathForTrain(hill, planned);
    EXPECT_EQ(rep.GetPlannedTrains(), 1u);

    OperationInfo loco;
    loco.loco_arrived = true;
    rep.HandleLocomotive(hill, Locomotive{LocoType::kElectro16}, loco);
    EXPECT_EQ(rep.GetArrivedLocos(), 1u);

    OperationInfo sent;
    sent.train_sent = true;
    rep.SendTrain(hill, sent);
    EXPECT_EQ(rep.GetSentTrains(), 1u);
}