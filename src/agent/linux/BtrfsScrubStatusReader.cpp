
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string_view>
#include <vector>

#include "BtrfsScrubStatusReader.h"


namespace
{
    // How often btrfs-progs rewrites the status file while scrub is running
    constexpr auto statusUpdateInterval = std::chrono::seconds(5);

    // Unfinished scrub is considered interrupted when the file has not been updated for that long.
    // A few updates may be delayed by heavy IO, so allow for some of them to be missed.
    constexpr auto activityTimeout = 12 * statusUpdateInterval;

    struct DeviceScrub
    {
        std::chrono::sys_seconds started;
        bool finished;
        bool canceled;
    };

    // Line format: <fs uuid>:<device id>|<key>:<number>|<key>:<number>...
    std::optional<DeviceScrub> parseLine(const std::string& line, const std::string& filesystemUuid)
    {
        if (!line.starts_with(filesystemUuid + ":"))
            return std::nullopt;

        std::map<std::string, std::int64_t> values;
        std::istringstream stream(line);
        std::string field;
        std::getline(stream, field, '|');           // drop uuid and device id

        while (std::getline(stream, field, '|'))
        {
            const auto separator = field.find(':');
            if (separator == std::string::npos)
                return std::nullopt;

            const auto number = std::string_view(field).substr(separator + 1);
            std::int64_t value = 0;
            const auto [end, error] = std::from_chars(number.data(), number.data() + number.size(), value);
            if (error != std::errc{} || end != number.data() + number.size())
                return std::nullopt;

            values[field.substr(0, separator)] = value;
        }

        if (!values.contains("t_start") || !values.contains("finished") || !values.contains("canceled"))
            return std::nullopt;

        const auto started = std::max(values["t_start"], values["t_resumed"]);

        return DeviceScrub {
            .started = std::chrono::sys_seconds(std::chrono::seconds(started)),
            .finished = values["finished"] != 0,
            .canceled = values["canceled"] != 0
        };
    }
}


BtrfsScrubStatusReader::BtrfsScrubStatusReader(std::filesystem::path statusDir)
    : m_statusDir(std::move(statusDir))
{
}


BtrfsScrubStatus BtrfsScrubStatusReader::Read(const std::string& filesystemUuid)
{
    using State = BtrfsScrubStatus::State;

    const auto path = m_statusDir / ("scrub.status." + filesystemUuid);

    // Distinguish a missing file (no scrub so far) from an inaccessible one (no permissions)
    std::error_code error;
    const bool exists = std::filesystem::exists(path, error);
    if (error)
        return {State::Unknown};
    if (!exists)
        return {State::NeverRun};

    const auto modified = std::filesystem::last_write_time(path, error);
    if (error)
        return {State::Unknown};

    std::ifstream file(path);
    if (!file)
        return {State::Unknown};

    const std::string content(std::istreambuf_iterator<char>(file), {});
    const bool active = std::filesystem::file_time_type::clock::now() - modified < activityTimeout;

    return parse(content, filesystemUuid, active);
}


BtrfsScrubStatus BtrfsScrubStatusReader::parse(const std::string& content,
                                               const std::string& filesystemUuid,
                                               bool statusFileActive)
{
    using State = BtrfsScrubStatus::State;

    std::istringstream stream(content);
    std::string line;

    if (!std::getline(stream, line) || line != "scrub status:1")
        return {State::Unknown};

    // There is one line per device. When only a single device was scrubbed, btrfs-progs drops
    // entries of the other ones, so a missing device does not mean it was never scrubbed.
    std::vector<DeviceScrub> devices;
    while (std::getline(stream, line))
        if (const auto device = parseLine(line, filesystemUuid))
            devices.push_back(*device);

    if (devices.empty())
        return {State::Unknown};

    // the filesystem is as fresh as its least recently scrubbed device
    const auto oldest = std::ranges::min(devices, {}, &DeviceScrub::started).started;

    const bool unfinished = std::ranges::any_of(devices, [](const auto& device) { return !device.finished; });
    const bool canceled = std::ranges::any_of(devices, &DeviceScrub::canceled);

    if (unfinished && statusFileActive)
        return {State::Running, oldest};

    return {unfinished || canceled ? State::Interrupted : State::Finished, oldest};
}
