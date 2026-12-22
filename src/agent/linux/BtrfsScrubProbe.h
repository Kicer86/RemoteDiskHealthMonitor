
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "../IProbe.h"
#include "BtrfsDetector.h"
#include "IBtrfsScrubStatusReader.h"


// Checks if a single btrfs filesystem is being scrubbed regularly.
// The result is reported for each disk the filesystem is placed on.
class BtrfsScrubProbe : public IProbe
{
public:
    using Clock = std::function<std::chrono::system_clock::time_point()>;

    BtrfsScrubProbe(BtrfsFilesystem filesystem,
                    std::unique_ptr<IBtrfsScrubStatusReader> reader,
                    Clock clock = std::chrono::system_clock::now);

    RefreshPolicy GetRefreshPolicy() const override;
    void Refresh(const std::vector<Disk>& disks) override;

    bool AppliesTo(const Disk& disk) const override;
    GeneralHealth::Health GetStatus(const Disk& disk) const override;
    nlohmann::json GetRawData(const Disk& disk) const override;

private:
    BtrfsFilesystem m_filesystem;
    std::unique_ptr<IBtrfsScrubStatusReader> m_reader;
    Clock m_clock;

    BtrfsScrubStatus m_status;
    GeneralHealth::Health m_health = GeneralHealth::UNKNOWN;
    std::string m_message;
};
