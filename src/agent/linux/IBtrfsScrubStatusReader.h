
#pragma once

#include <chrono>
#include <string>


struct BtrfsScrubStatus
{
    enum class State
    {
        Unknown,            // status could not be read
        NeverRun,
        Running,
        Interrupted,        // cancelled, or stopped before completion (reboot, crash)
        Finished,
    };

    State state = State::Unknown;
    std::chrono::sys_seconds lastScrub{};       // valid for Running, Interrupted and Finished

    bool operator==(const BtrfsScrubStatus&) const = default;
};


class IBtrfsScrubStatusReader
{
public:
    virtual ~IBtrfsScrubStatusReader() = default;

    virtual BtrfsScrubStatus Read(const std::string& filesystemUuid) = 0;
};
