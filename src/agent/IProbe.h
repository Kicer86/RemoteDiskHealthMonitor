#pragma once

#include <chrono>
#include <vector>

#include <nlohmann/json.hpp>

#include "common/GeneralHealth.h"
#include "agent/Disk.h"


struct RefreshPolicy
{
    std::chrono::seconds interval{0};
    bool proactiveCollection = false;

    bool operator==(const RefreshPolicy&) const = default;
};


class IProbe
{
public:
    virtual ~IProbe() = default;

    [[nodiscard]] virtual RefreshPolicy GetRefreshPolicy() const = 0;
    virtual void Refresh(const std::vector<Disk>& disks) = 0;

    // Probes which are meaningful only for some of the disks should override this method
    [[nodiscard]] virtual bool AppliesTo(const Disk&) const { return true; }

    [[nodiscard]] virtual GeneralHealth::Health GetStatus(const Disk& _disk) const = 0;
    [[nodiscard]] virtual nlohmann::json GetRawData(const Disk& _disk) const = 0;
};