
#pragma once

#include <filesystem>

#include "IBtrfsScrubStatusReader.h"


// Reads scrub status files maintained by btrfs-progs.
// Files are used instead of `btrfs scrub status`, as they contain plain timestamps
// and do not require the filesystem to be mounted.
class BtrfsScrubStatusReader : public IBtrfsScrubStatusReader
{
public:
    explicit BtrfsScrubStatusReader(std::filesystem::path statusDir = "/var/lib/btrfs");

    BtrfsScrubStatus Read(const std::string& filesystemUuid) override;

    // statusFileActive: status file was updated recently, so unfinished scrub is still in progress
    static BtrfsScrubStatus parse(const std::string& content,
                                  const std::string& filesystemUuid,
                                  bool statusFileActive);

private:
    std::filesystem::path m_statusDir;
};
