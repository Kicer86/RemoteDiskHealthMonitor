#include <gmock/gmock.h>

#include "linux/BtrfsDetector.h"


using testing::ElementsAre;
using testing::IsEmpty;


TEST(BtrfsDetectorTest, ignoresOtherFilesystems)
{
    const auto filesystems = BtrfsDetector::parse(R"({"blockdevices": [
        {"name": "sda", "type": "disk", "fstype": null, "uuid": null, "label": null, "children": [
            {"name": "sda1", "type": "part", "fstype": "ext4", "uuid": "aaaa", "label": "root"}
        ]},
        {"name": "sr0", "type": "rom", "fstype": null, "uuid": null, "label": null}
    ]})");

    EXPECT_THAT(filesystems, IsEmpty());
}


TEST(BtrfsDetectorTest, joinsDevicesOfOneFilesystem)
{
    const auto filesystems = BtrfsDetector::parse(R"({"blockdevices": [
        {"name": "sda", "type": "disk", "fstype": "btrfs", "uuid": "aaaa", "label": "data"},
        {"name": "sdb", "type": "disk", "fstype": "btrfs", "uuid": "aaaa", "label": "data"}
    ]})");

    EXPECT_THAT(filesystems, ElementsAre(BtrfsFilesystem{"aaaa", "data", {"sda", "sdb"}}));
}


TEST(BtrfsDetectorTest, separatesFilesystemsOfOneDisk)
{
    const auto filesystems = BtrfsDetector::parse(R"({"blockdevices": [
        {"name": "sda", "type": "disk", "fstype": null, "uuid": null, "label": null, "children": [
            {"name": "sda1", "type": "part", "fstype": "btrfs", "uuid": "aaaa", "label": null},
            {"name": "sda2", "type": "part", "fstype": "btrfs", "uuid": "bbbb", "label": null}
        ]}
    ]})");

    EXPECT_THAT(filesystems, ElementsAre(BtrfsFilesystem{"aaaa", "", {"sda"}},
                                         BtrfsFilesystem{"bbbb", "", {"sda"}}));
}


TEST(BtrfsDetectorTest, findsDisksUnderNestedDevices)
{
    const auto filesystems = BtrfsDetector::parse(R"({"blockdevices": [
        {"name": "nvme0n1", "type": "disk", "fstype": null, "uuid": null, "label": null, "children": [
            {"name": "nvme0n1p2", "type": "part", "fstype": "crypto_LUKS", "uuid": "cccc", "label": null, "children": [
                {"name": "root", "type": "crypt", "fstype": "btrfs", "uuid": "aaaa", "label": null}
            ]}
        ]},
        {"name": "sda", "type": "disk", "fstype": "linux_raid_member", "uuid": "dddd", "label": null, "children": [
            {"name": "md0", "type": "raid1", "fstype": "btrfs", "uuid": "bbbb", "label": null}
        ]},
        {"name": "sdb", "type": "disk", "fstype": "linux_raid_member", "uuid": "dddd", "label": null, "children": [
            {"name": "md0", "type": "raid1", "fstype": "btrfs", "uuid": "bbbb", "label": null}
        ]}
    ]})");

    EXPECT_THAT(filesystems, ElementsAre(BtrfsFilesystem{"aaaa", "", {"nvme0n1"}},
                                         BtrfsFilesystem{"bbbb", "", {"md0", "sda", "sdb"}}));
}


TEST(BtrfsDetectorTest, invalidOutputGivesNoFilesystems)
{
    EXPECT_THAT(BtrfsDetector::parse(""), IsEmpty());
    EXPECT_THAT(BtrfsDetector::parse("lsblk: error"), IsEmpty());
    EXPECT_THAT(BtrfsDetector::parse("[]"), IsEmpty());
    EXPECT_THAT(BtrfsDetector::parse(R"({"blockdevices": null})"), IsEmpty());
}
