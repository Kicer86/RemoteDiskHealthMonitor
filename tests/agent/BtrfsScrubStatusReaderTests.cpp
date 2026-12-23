#include <filesystem>
#include <fstream>

#include <stdlib.h>
#include <unistd.h>

#include <gtest/gtest.h>

#include "linux/BtrfsScrubStatusReader.h"


using State = BtrfsScrubStatus::State;

namespace
{
    const std::string uuid = "01234567-89ab-cdef-0123-456789abcdef";
    const std::string header = "scrub status:1\n";

    std::string device(int id, long started, long resumed, bool canceled, bool finished)
    {
        return uuid + ":" + std::to_string(id) +
            "|data_extents_scrubbed:123|tree_extents_scrubbed:45|data_bytes_scrubbed:6789"
            "|tree_bytes_scrubbed:737280|read_errors:0|csum_errors:0|verify_errors:0|no_csum:32"
            "|csum_discards:0|super_errors:0|malloc_errors:0|uncorrectable_errors:0"
            "|corrected_errors:0|last_physical:1103101952"
            "|t_start:" + std::to_string(started) +
            "|t_resumed:" + std::to_string(resumed) +
            "|duration:60"
            "|canceled:" + std::to_string(canceled) +
            "|finished:" + std::to_string(finished) + "\n";
    }

    BtrfsScrubStatus status(State state, long time)
    {
        return {state, std::chrono::sys_seconds(std::chrono::seconds(time))};
    }

    BtrfsScrubStatus parse(const std::string& content, bool active = false)
    {
        return BtrfsScrubStatusReader::parse(content, uuid, active);
    }
}


TEST(BtrfsScrubStatusReaderTest, finishedScrub)
{
    EXPECT_EQ(parse(header + device(1, 1000, 0, false, true)), status(State::Finished, 1000));
}


TEST(BtrfsScrubStatusReaderTest, resumedScrubUsesResumeTime)
{
    EXPECT_EQ(parse(header + device(1, 1000, 5000, false, true)), status(State::Finished, 5000));
}


TEST(BtrfsScrubStatusReaderTest, leastRecentlyScrubbedDeviceWins)
{
    const auto content = header + device(1, 3000, 0, false, true)
                                + device(2, 1000, 0, false, true)
                                + device(3, 2000, 0, false, true);

    EXPECT_EQ(parse(content), status(State::Finished, 1000));
}


TEST(BtrfsScrubStatusReaderTest, canceledScrubIsInterrupted)
{
    // btrfs-progs sets both flags when scrub is cancelled
    const auto content = header + device(1, 1000, 0, false, true)
                                + device(2, 1000, 0, true, true);

    EXPECT_EQ(parse(content), status(State::Interrupted, 1000));
}


TEST(BtrfsScrubStatusReaderTest, unfinishedScrubDependsOnFileActivity)
{
    const auto content = header + device(1, 1000, 0, false, true)
                                + device(2, 1000, 0, false, false);

    EXPECT_EQ(parse(content, true), status(State::Running, 1000));
    EXPECT_EQ(parse(content, false), status(State::Interrupted, 1000));
}


TEST(BtrfsScrubStatusReaderTest, invalidContentIsUnknown)
{
    EXPECT_EQ(parse("").state, State::Unknown);
    EXPECT_EQ(parse(header).state, State::Unknown);
    EXPECT_EQ(parse("scrub status:2\n" + device(1, 1000, 0, false, true)).state, State::Unknown);
    EXPECT_EQ(parse(header + uuid + ":1|t_start:abc|canceled:0|finished:1\n").state, State::Unknown);
    EXPECT_EQ(parse(header + uuid + ":1|t_start:1000\n").state, State::Unknown);
    EXPECT_EQ(parse(header + "other-uuid:1|t_start:1000|canceled:0|finished:1\n").state, State::Unknown);
}


class BtrfsScrubStatusReaderFileTest : public testing::Test
{
protected:
    void SetUp() override
    {
        std::string pattern = testing::TempDir() + "rdhm-scrub-XXXXXX";
        ASSERT_NE(mkdtemp(pattern.data()), nullptr);
        m_dir = pattern;
    }

    void TearDown() override
    {
        std::filesystem::remove_all(m_dir);
    }

    void write(const std::string& content)
    {
        std::ofstream(statusFile()) << content;
    }

    std::filesystem::path statusFile() const
    {
        return m_dir / ("scrub.status." + uuid);
    }

    std::filesystem::path m_dir;
};


TEST_F(BtrfsScrubStatusReaderFileTest, missingFileMeansNoScrub)
{
    EXPECT_EQ(BtrfsScrubStatusReader(m_dir).Read(uuid).state, State::NeverRun);
    EXPECT_EQ(BtrfsScrubStatusReader(m_dir / "missing").Read(uuid).state, State::NeverRun);
}


TEST_F(BtrfsScrubStatusReaderFileTest, readsStatusFile)
{
    write(header + device(1, 1000, 0, false, true));

    EXPECT_EQ(BtrfsScrubStatusReader(m_dir).Read(uuid), status(State::Finished, 1000));
}


TEST_F(BtrfsScrubStatusReaderFileTest, modificationTimeTellsRunningFromInterrupted)
{
    write(header + device(1, 1000, 0, false, false));
    EXPECT_EQ(BtrfsScrubStatusReader(m_dir).Read(uuid).state, State::Running);

    std::filesystem::last_write_time(statusFile(),
                                     std::filesystem::file_time_type::clock::now() - std::chrono::hours(1));
    EXPECT_EQ(BtrfsScrubStatusReader(m_dir).Read(uuid).state, State::Interrupted);
}


TEST_F(BtrfsScrubStatusReaderFileTest, inaccessibleFileIsUnknown)
{
    if (geteuid() == 0)
        GTEST_SKIP() << "root ignores file permissions";

    write(header + device(1, 1000, 0, false, true));

    std::filesystem::permissions(statusFile(), std::filesystem::perms::none);
    EXPECT_EQ(BtrfsScrubStatusReader(m_dir).Read(uuid).state, State::Unknown);

    std::filesystem::permissions(m_dir, std::filesystem::perms::none);
    EXPECT_EQ(BtrfsScrubStatusReader(m_dir).Read(uuid).state, State::Unknown);

    std::filesystem::permissions(m_dir, std::filesystem::perms::owner_all);
}
