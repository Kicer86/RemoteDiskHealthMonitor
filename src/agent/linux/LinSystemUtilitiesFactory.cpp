
#include <cstdio>
#include <algorithm>
#include <array>
#include <iostream>
#include <string>

#include "../SystemUtilitiesFactory.h"
#include "BtrfsDetector.h"
#include "BtrfsScrubProbe.h"
#include "BtrfsScrubStatusReader.h"
#include "LinuxDiskCollector.h"
#include "LinGeneralAnalyzer.h"
#include "../SmartHealthAnalyzer.h"
#include "../SmartReader.h"
#include "LsblkOutputParser.h"


namespace
{
    class LinuxDiskCollectorWrapper: public IDiskCollector
    {
        public:
            LinuxDiskCollectorWrapper(std::shared_ptr<IDiskCollector> collector)
                : m_collector(collector)
            {

            }

            std::vector<Disk> GetDisksList() override
            {
                return m_collector->GetDisksList();
            }

        private:
            std::shared_ptr<IDiskCollector> m_collector;
    };

    std::string runCommand(const char* command)
    {
        std::string output;
        std::array<char, 4096> buffer;

        FILE* pipe = popen(command, "r");
        if (pipe)
        {
            while (fgets(buffer.data(), buffer.size(), pipe) != nullptr)
                output += buffer.data();
            pclose(pipe);
        }

        return output;
    }
}


struct SystemUtilitiesFactory::State
{
    State()
    {
        const auto diskData = LsblkOutputParser::parse(runCommand("lsblk -rMb"));

        m_diskCollector = std::make_unique<LinuxDiskCollector>(diskData);
    }

    std::shared_ptr<LinuxDiskCollector> m_diskCollector;
};


SystemUtilitiesFactory::SystemUtilitiesFactory()
    : m_state(std::make_unique<State>())
{

}


SystemUtilitiesFactory::~SystemUtilitiesFactory()
{

}


std::unique_ptr<IDiskCollector> SystemUtilitiesFactory::diskCollector()
{
    return std::make_unique<LinuxDiskCollectorWrapper>(m_state->m_diskCollector);
}


std::vector<std::unique_ptr<IProbe>> SystemUtilitiesFactory::getProbes()
{
    std::vector<std::unique_ptr<IProbe>> probes;
    probes.emplace_back(std::make_unique<LinGeneralAnalyzer>(m_state->m_diskCollector));
    probes.emplace_back(std::make_unique<SmartHealthAnalyzer>(std::make_unique<SmartReader>()));

    const auto disks = m_state->m_diskCollector->GetDisksList();
    for (const auto& filesystem : BtrfsDetector::parse(runCommand("lsblk -J -o NAME,TYPE,FSTYPE,UUID,LABEL")))
    {
        auto probe = std::make_unique<BtrfsScrubProbe>(filesystem, std::make_unique<BtrfsScrubStatusReader>());

        // skip filesystems which are not placed on any of monitored disks (loop devices etc)
        if (std::ranges::none_of(disks, [&probe](const Disk& disk) { return probe->AppliesTo(disk); }))
            continue;

        std::cout << "Found btrfs filesystem: " << filesystem.uuid << "\n";
        probes.push_back(std::move(probe));
    }

    return probes;
}
