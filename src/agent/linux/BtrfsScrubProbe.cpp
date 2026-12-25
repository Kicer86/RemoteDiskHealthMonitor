
#include <ctime>

#include "BtrfsScrubProbe.h"


namespace
{
    constexpr std::chrono::seconds maxScrubAge = std::chrono::months(2);

    // A completed, recent scrub only gets older, so there is no need to check it often.
    // Any other state may change at any time (scrub gets started, finishes or is interrupted).
    constexpr auto settledRefreshInterval = std::chrono::hours(24);
    constexpr auto unsettledRefreshInterval = std::chrono::minutes(15);

    std::string formatDate(std::chrono::sys_seconds time)
    {
        const std::time_t timestamp = time.time_since_epoch().count();
        std::tm utc{};
        char buffer[32] = {};

        gmtime_r(&timestamp, &utc);
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &utc);

        return buffer;
    }

    std::string stateToString(BtrfsScrubStatus::State state)
    {
        using State = BtrfsScrubStatus::State;

        switch (state)
        {
            case State::Unknown:     return "unknown";
            case State::NeverRun:    return "never-run";
            case State::Running:     return "running";
            case State::Interrupted: return "interrupted";
            case State::Finished:    return "finished";
        }
        return "unknown";
    }
}


BtrfsScrubProbe::BtrfsScrubProbe(BtrfsFilesystem filesystem,
                                 std::unique_ptr<IBtrfsScrubStatusReader> reader,
                                 Clock clock)
    : m_filesystem(std::move(filesystem))
    , m_reader(std::move(reader))
    , m_clock(std::move(clock))
{
}


RefreshPolicy BtrfsScrubProbe::GetRefreshPolicy() const
{
    const bool settled = m_status.state == BtrfsScrubStatus::State::Finished &&
                         m_health == GeneralHealth::GOOD;

    if (settled)
        return {settledRefreshInterval, true};

    return {unsettledRefreshInterval, true};
}


void BtrfsScrubProbe::Refresh(const std::vector<Disk>&)
{
    using State = BtrfsScrubStatus::State;

    m_status = m_reader->Read(m_filesystem.uuid);

    const auto date = formatDate(m_status.lastScrub);

    switch (m_status.state)
    {
        case State::Unknown:
            m_health = GeneralHealth::UNKNOWN;
            m_message = "Could not read scrub status";
            break;

        case State::NeverRun:
            m_health = GeneralHealth::CHECK_STATUS;
            m_message = "Filesystem has never been scrubbed";
            break;

        case State::Running:
            m_health = GeneralHealth::GOOD;
            m_message = "Scrub in progress, started on " + date;
            break;

        case State::Interrupted:
            m_health = GeneralHealth::CHECK_STATUS;
            m_message = "Scrub started on " + date + " did not complete";
            break;

        case State::Finished:
        {
            const auto age = m_clock() - m_status.lastScrub;
            const auto days = std::chrono::duration_cast<std::chrono::days>(age).count();

            m_health = age > maxScrubAge ? GeneralHealth::CHECK_STATUS : GeneralHealth::GOOD;
            m_message = "Last scrub: " + date + " (" + std::to_string(days) + " days ago)";
            if (m_health == GeneralHealth::CHECK_STATUS)
                m_message += ", it should be run at least every 2 months";
            break;
        }
    }
}


bool BtrfsScrubProbe::AppliesTo(const Disk& disk) const
{
    return m_filesystem.disks.contains(disk.GetDeviceId());
}


GeneralHealth::Health BtrfsScrubProbe::GetStatus(const Disk& disk) const
{
    return AppliesTo(disk) ? m_health : GeneralHealth::UNKNOWN;
}


nlohmann::json BtrfsScrubProbe::GetRawData(const Disk&) const
{
    using State = BtrfsScrubStatus::State;

    nlohmann::json data{
        {"type", "btrfs-scrub"},
        {"uuid", m_filesystem.uuid},
        {"label", m_filesystem.label},
        {"state", stateToString(m_status.state)},
        {"value", m_message}
    };

    if (m_status.state != State::Unknown && m_status.state != State::NeverRun)
        data["lastScrub"] = m_status.lastScrub.time_since_epoch().count();

    return data;
}
