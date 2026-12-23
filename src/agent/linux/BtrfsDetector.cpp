
#include <iostream>
#include <map>

#include <nlohmann/json.hpp>

#include "BtrfsDetector.h"


namespace
{
    // lsblk reports missing values as null
    std::string stringField(const nlohmann::json& node, const char* key)
    {
        const auto it = node.find(key);
        return it != node.end() && it->is_string() ? it->get<std::string>() : std::string{};
    }

    void collect(const nlohmann::json& nodes,
                 const std::set<std::string>& parentDisks,
                 std::map<std::string, BtrfsFilesystem>& filesystems)
    {
        if (!nodes.is_array())
            return;

        for (const auto& node : nodes)
        {
            if (!node.is_object())
                continue;

            // Filesystem may be placed directly on a disk, on a partition or deeper
            // (LUKS, LVM...). Track every device which is presented as a disk by the agent.
            auto disks = parentDisks;
            const auto type = stringField(node, "type");
            if (type == "disk" || type.starts_with("raid"))
                disks.insert(stringField(node, "name"));

            const auto uuid = stringField(node, "uuid");
            if (stringField(node, "fstype") == "btrfs" && !uuid.empty())
            {
                // multi-device filesystem: each member device has the same UUID
                auto& filesystem = filesystems[uuid];
                filesystem.uuid = uuid;
                filesystem.label = stringField(node, "label");
                filesystem.disks.insert(disks.begin(), disks.end());
            }

            if (const auto children = node.find("children"); children != node.end())
                collect(*children, disks, filesystems);
        }
    }
}


std::vector<BtrfsFilesystem> BtrfsDetector::parse(const std::string& lsblkJson)
{
    const auto root = nlohmann::json::parse(lsblkJson, nullptr, false);
    if (!root.is_object() || !root.contains("blockdevices"))
    {
        std::cerr << "Could not parse lsblk output, btrfs filesystems will not be monitored" << std::endl;
        return {};
    }

    std::map<std::string, BtrfsFilesystem> filesystems;
    collect(root["blockdevices"], {}, filesystems);

    std::vector<BtrfsFilesystem> result;
    for (auto& [uuid, filesystem] : filesystems)
        result.push_back(std::move(filesystem));

    return result;
}
