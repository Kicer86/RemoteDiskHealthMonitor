#include <gmock/gmock.h>

#include "linux/BtrfsScrubProbe.h"
#include "IBtrfsScrubStatusReaderMock.h"


using namespace std::chrono_literals;
using testing::HasSubstr;
using testing::Return;
using State = BtrfsScrubStatus::State;


class BtrfsScrubProbeTest : public testing::Test
{
protected:
    BtrfsScrubProbeTest()
    {
        auto reader = std::make_unique<IBtrfsScrubStatusReaderMock>();
        m_reader = reader.get();
        m_probe = std::make_unique<BtrfsScrubProbe>(BtrfsFilesystem{"aaaa", "data", {"sda", "sdb"}},
                                                    std::move(reader),
                                                    [this] { return m_now; });
    }

    void refresh(State state, std::chrono::seconds age = 0s)
    {
        EXPECT_CALL(*m_reader, Read("aaaa")).WillOnce(Return(BtrfsScrubStatus{state, m_now - age}));
        m_probe->Refresh({});
    }

    const std::chrono::sys_seconds m_now = std::chrono::sys_days(std::chrono::year(2026) / 12 / 22);
    const Disk m_disk{"sda"};
    IBtrfsScrubStatusReaderMock* m_reader = nullptr;
    std::unique_ptr<BtrfsScrubProbe> m_probe;
};


TEST_F(BtrfsScrubProbeTest, recentScrubIsCheckedOnceADay)
{
    refresh(State::Finished, 24h * 10);
    EXPECT_EQ(m_probe->GetRefreshPolicy(), (RefreshPolicy{24h, true}));
}


TEST_F(BtrfsScrubProbeTest, otherStatesAreCheckedMoreOften)
{
    const RefreshPolicy frequent{15min, true};

    for (const auto state : {State::Unknown, State::NeverRun, State::Running, State::Interrupted})
    {
        refresh(state);
        EXPECT_EQ(m_probe->GetRefreshPolicy(), frequent);
    }

    refresh(State::Finished, 24h * 62);
    EXPECT_EQ(m_probe->GetRefreshPolicy(), frequent);

    // back to normal once scrub is completed
    refresh(State::Finished);
    EXPECT_EQ(m_probe->GetRefreshPolicy(), (RefreshPolicy{24h, true}));
}


TEST_F(BtrfsScrubProbeTest, appliesOnlyToDisksOfFilesystem)
{
    refresh(State::NeverRun);

    EXPECT_TRUE(m_probe->AppliesTo(Disk("sda")));
    EXPECT_TRUE(m_probe->AppliesTo(Disk("sdb")));
    EXPECT_FALSE(m_probe->AppliesTo(Disk("sdc")));
    EXPECT_EQ(m_probe->GetStatus(Disk("sdb")), GeneralHealth::CHECK_STATUS);
    EXPECT_EQ(m_probe->GetStatus(Disk("sdc")), GeneralHealth::UNKNOWN);
}


TEST_F(BtrfsScrubProbeTest, isUnknownBeforeFirstRefresh)
{
    EXPECT_EQ(m_probe->GetStatus(m_disk), GeneralHealth::UNKNOWN);
}


TEST_F(BtrfsScrubProbeTest, recentScrubIsGood)
{
    refresh(State::Finished, 24h * 59);
    EXPECT_EQ(m_probe->GetStatus(m_disk), GeneralHealth::GOOD);
}


TEST_F(BtrfsScrubProbeTest, scrubOlderThanTwoMonthsIsWarning)
{
    refresh(State::Finished, 24h * 62);
    EXPECT_EQ(m_probe->GetStatus(m_disk), GeneralHealth::CHECK_STATUS);
}


TEST_F(BtrfsScrubProbeTest, unfinishedStates)
{
    refresh(State::Running);
    EXPECT_EQ(m_probe->GetStatus(m_disk), GeneralHealth::GOOD);

    refresh(State::Interrupted);
    EXPECT_EQ(m_probe->GetStatus(m_disk), GeneralHealth::CHECK_STATUS);

    refresh(State::Unknown);
    EXPECT_EQ(m_probe->GetStatus(m_disk), GeneralHealth::UNKNOWN);
}


TEST_F(BtrfsScrubProbeTest, rawDataDescribesFilesystemAndScrub)
{
    refresh(State::Finished, 24h * 10);

    const auto data = m_probe->GetRawData(m_disk);
    EXPECT_EQ(data["type"], "btrfs-scrub");
    EXPECT_EQ(data["uuid"], "aaaa");
    EXPECT_EQ(data["label"], "data");
    EXPECT_EQ(data["state"], "finished");
    EXPECT_EQ(data["lastScrub"], (m_now - 24h * 10).time_since_epoch().count());
    EXPECT_THAT(data["value"].get<std::string>(), HasSubstr("2026-12-12 (10 days ago)"));

    refresh(State::NeverRun);
    EXPECT_FALSE(m_probe->GetRawData(m_disk).contains("lastScrub"));
}
