
#pragma once

#include <set>
#include <string>
#include <vector>


struct BtrfsFilesystem
{
    std::string uuid;
    std::string label;
    std::set<std::string> disks;        // all disks holding any part of the filesystem

    bool operator==(const BtrfsFilesystem&) const = default;
};


class BtrfsDetector
{
public:
    // Expects output of: lsblk -J -o NAME,TYPE,FSTYPE,UUID,LABEL
    static std::vector<BtrfsFilesystem> parse(const std::string& lsblkJson);
};
