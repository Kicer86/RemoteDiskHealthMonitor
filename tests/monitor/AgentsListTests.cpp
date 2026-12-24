
#include <gmock/gmock.h>
#include <QSignalSpy>
#include <nlohmann/json.hpp>

#include "AgentsList.hpp"
#include "IAgentsStatusProviderMock.hpp"


using testing::_;
using testing::Contains;
using testing::InvokeArgument;
using testing::IsSupersetOf;
using testing::NiceMock;
using testing::UnorderedElementsAre;


TEST(AgentsListTest, isConstructible)
{
    EXPECT_TRUE( (std::is_constructible_v<AgentsList, IAgentsStatusProvider&, QObject *>) );
}


TEST(AgentsListTest, savesNewAgentInfo)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Zbysiu", QHostAddress("192.168.1.45"), 2301, AgentInformation::DetectionSource::Hardcoded);

    aal.addAgent(info1);
    aal.addAgent(info2);

    ASSERT_EQ(aal.rowCount({}), 2);
}


TEST(AgentsListTest, noDuplicatesAllowed)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);

    aal.addAgent(info1);
    aal.addAgent(info2);

    ASSERT_EQ(aal.rowCount({}), 1);
}


TEST(AgentsListTest, doubleAgentRemoveShouldBeSafe)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Zbysiu", QHostAddress("192.168.1.45"), 2301, AgentInformation::DetectionSource::Hardcoded);

    aal.addAgent(info1);
    aal.addAgent(info2);

    EXPECT_NO_THROW({
        aal.removeAgent(info1);
        aal.removeAgent(info1);
        aal.removeAgent(info2);
        aal.removeAgent(info2);
    });
}


TEST(AgentsListTest, removeAgentAtIgnoresInvalidIndexes)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);

    aal.addAgent(info);
    aal.removeAgentAt(-1);
    aal.removeAgentAt(1);

    ASSERT_EQ(aal.rowCount({}), 1);

    const auto& agents = aal.agents();
    EXPECT_THAT(agents, Contains(info));
}


TEST(AgentsListTest, agentRemoval)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Zbysiu", QHostAddress("192.168.1.45"), 2301, AgentInformation::DetectionSource::Hardcoded);

    aal.addAgent(info1);
    aal.addAgent(info2);

    aal.removeAgent(info1);
    ASSERT_EQ(aal.rowCount({}), 1);

    const auto& agents = aal.agents();
    EXPECT_THAT(agents, Contains(info2));
}


TEST(AgentsListTest, zeroconfLossDoesNotRemoveMatchingHardcodedAgent)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation hardcoded("Agent", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation zeroconf("Agent", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::ZeroConf);

    aal.addAgent(hardcoded);
    aal.removeAgent(zeroconf);

    ASSERT_EQ(aal.rowCount({}), 1);

    const QModelIndex idx = aal.index(0, 0);
    EXPECT_EQ(idx.data(AgentsList::AgentDetectionTypeRole),
              static_cast<int>(AgentInformation::DetectionSource::Hardcoded));
}


TEST(AgentsListTest, hardcodedDuplicatePromotesExistingZeroconfAgent)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation zeroconf("Agent", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::ZeroConf);
    AgentInformation hardcoded("Agent", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);

    aal.addAgent(zeroconf);
    aal.addAgent(hardcoded);

    ASSERT_EQ(aal.rowCount({}), 1);

    const QModelIndex idx = aal.index(0, 0);
    EXPECT_EQ(idx.data(AgentsList::AgentDetectionTypeRole),
              static_cast<int>(AgentInformation::DetectionSource::Hardcoded));

    aal.removeAgent(zeroconf);

    EXPECT_EQ(aal.rowCount({}), 1);
}


TEST(AgentsListTest, listofAvailableRoles)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    QStringList listOfRoles;

    const auto roles = aal.roleNames();
    for(auto it = roles.begin(); it != roles.end(); ++it)
        listOfRoles.append(it.value());

    EXPECT_THAT(listOfRoles, IsSupersetOf( {"agentName", "agentHealth", "agentDetectionType",
                                            "agentHost", "agentPort", "agentConnectionState"} ));
}


TEST(AgentsListTest, exposesAgentsToView)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Zbysiu", QHostAddress("192.168.1.45"), 2301, AgentInformation::DetectionSource::Hardcoded);

    aal.addAgent(info1);
    aal.addAgent(info2);

    const auto idx1 = aal.index(0, 0);
    const auto idx2 = aal.index(1, 0);

    QStringList names;
    names.append(idx1.data(AgentsList::AgentNameRole).toString());
    names.append(idx2.data(AgentsList::AgentNameRole).toString());

    EXPECT_THAT(names, UnorderedElementsAre("Krzysiu", "Zbysiu"));
}


TEST(AgentsListTest, emitsSignalsWhenAgentsAdded)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Zbysiu", QHostAddress("192.168.1.45"), 2301, AgentInformation::DetectionSource::Hardcoded);

    QSignalSpy newRowsSpy(&aal, &AgentsList::rowsInserted);

    aal.addAgent(info1);
    aal.addAgent(info2);

    ASSERT_EQ(newRowsSpy.count(), 2);

    // verify first emission
    EXPECT_EQ(newRowsSpy.at(0).at(0), QModelIndex());   // no parent
    EXPECT_EQ(newRowsSpy.at(0).at(1), 0);               // first row
    EXPECT_EQ(newRowsSpy.at(0).at(2), 0);               // 1 item

    // verify second emission
    EXPECT_EQ(newRowsSpy.at(1).at(0), QModelIndex());   // no parent
    EXPECT_EQ(newRowsSpy.at(1).at(1), 1);               // second row
    EXPECT_EQ(newRowsSpy.at(1).at(2), 1);               // 1 item
}


TEST(AgentsListTest, emitsSignalsWhenAgentsRemoved)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Zbysiu", QHostAddress("192.168.1.45"), 2301, AgentInformation::DetectionSource::Hardcoded);

    QSignalSpy removedRowsSpy(&aal, &AgentsList::rowsRemoved);

    aal.addAgent(info1);
    aal.addAgent(info2);

    aal.removeAgent(info2);
    aal.removeAgent(info1);

    ASSERT_EQ(removedRowsSpy.count(), 2);

    // verify first emission
    EXPECT_EQ(removedRowsSpy.at(0).at(0), QModelIndex());   // no parent
    EXPECT_EQ(removedRowsSpy.at(0).at(1), 1);               // second row
    EXPECT_EQ(removedRowsSpy.at(0).at(2), 1);               // 1 item

    // verify second emission
    EXPECT_EQ(removedRowsSpy.at(1).at(0), QModelIndex());   // no parent
    EXPECT_EQ(removedRowsSpy.at(1).at(1), 0);               // first row
    EXPECT_EQ(removedRowsSpy.at(1).at(2), 0);               // 1 item
}


TEST(AgentsListTest, itemsShouldBeChildless)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Zbysiu", QHostAddress("192.168.1.45"), 2301, AgentInformation::DetectionSource::Hardcoded);

    aal.addAgent(info1);
    aal.addAgent(info2);

    const QModelIndex idx1 = aal.index(0, 0, {});
    const QModelIndex idx2 = aal.index(1, 0, {});

    EXPECT_EQ(aal.rowCount(idx1), 0);
    EXPECT_EQ(aal.rowCount(idx2), 0);
}


TEST(AgentsListTest, fetchHealthOfNewAgents)
{
    IAgentsStatusProviderMock statusProvider;

    AgentsList aal(statusProvider);

    AgentInformation info1("Krzysiu", QHostAddress("192.168.1.12"), 2300, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Zbysiu", QHostAddress("192.168.1.45"), 2301, AgentInformation::DetectionSource::Hardcoded);

    EXPECT_CALL(statusProvider, observe(info1)).Times(1);
    EXPECT_CALL(statusProvider, observe(info2)).Times(1);

    aal.addAgent(info1);
    aal.addAgent(info2);
    aal.addAgent(info2);

    ASSERT_EQ(aal.rowCount({}), 2);
}


TEST(AgentsListTest, healthUpdatesAfterFetch)
{
    IAgentsStatusProviderMock statusProvider;

    AgentsList aal(statusProvider);

    AgentInformation info1("John Connor", QHostAddress("192.168.1.15"), 1998, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("T-1000", QHostAddress("192.168.1.16"), 1998, AgentInformation::DetectionSource::Hardcoded);

    EXPECT_CALL(statusProvider, observe(info1)).Times(1);
    EXPECT_CALL(statusProvider, observe(info2)).Times(1);

    aal.addAgent(info1);
    aal.addAgent(info2);

    emit statusProvider.statusChanged(info1, GeneralHealth::GOOD);
    emit statusProvider.statusChanged(info2, GeneralHealth::BAD);

    const QModelIndex idx1 = aal.index(0, 0);
    const QModelIndex idx2 = aal.index(1, 0);

    EXPECT_EQ(idx1.data(AgentsList::AgentHealthRole), GeneralHealth::GOOD);
    EXPECT_EQ(idx2.data(AgentsList::AgentHealthRole), GeneralHealth::BAD);
}


TEST(AgentsListTest, exposesHostAndPort)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info("Agent", QHostAddress("10.0.0.5"), 1630, AgentInformation::DetectionSource::Hardcoded);
    aal.addAgent(info);

    const auto idx = aal.index(0, 0);
    EXPECT_EQ(idx.data(AgentsList::AgentHostRole).toString(), "10.0.0.5");
    EXPECT_EQ(idx.data(AgentsList::AgentPortRole).toInt(), 1630);
}


TEST(AgentsListTest, connectionStateUpdates)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info("Agent", QHostAddress("10.0.0.5"), 1630, AgentInformation::DetectionSource::Hardcoded);
    aal.addAgent(info);

    const auto idx = aal.index(0, 0);

    // Default state should be Disconnected
    EXPECT_EQ(idx.data(AgentsList::AgentConnectionStateRole).toInt(),
              static_cast<int>(ConnectionState::Disconnected));

    // Update to Connected
    emit statusProvider.connectionStateChanged(info, ConnectionState::Connected);
    EXPECT_EQ(idx.data(AgentsList::AgentConnectionStateRole).toInt(),
              static_cast<int>(ConnectionState::Connected));

    // Update to Error
    emit statusProvider.connectionStateChanged(info, ConnectionState::Error);
    EXPECT_EQ(idx.data(AgentsList::AgentConnectionStateRole).toInt(),
              static_cast<int>(ConnectionState::Error));
}


TEST(AgentsListTest, unobserveCalledOnAgentRemoval)
{
    IAgentsStatusProviderMock statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info("TestAgent", QHostAddress("192.168.1.1"), 1630, AgentInformation::DetectionSource::Hardcoded);

    EXPECT_CALL(statusProvider, observe(info)).Times(1);
    aal.addAgent(info);

    EXPECT_CALL(statusProvider, unobserve(info)).Times(1);
    aal.removeAgent(info);

    ASSERT_EQ(aal.rowCount({}), 0);
}


TEST(AgentsListTest, diskInfoDataReturnsJsonStrings)
{
    NiceMock<IAgentsStatusProviderMock> statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info("Agent", QHostAddress("10.0.0.5"), 1630, AgentInformation::DetectionSource::Hardcoded);
    aal.addAgent(info);

    // Create disk with a text probe
    ProbeStatus textProbe;
    textProbe.health = GeneralHealth::GOOD;
    textProbe.rawData = nlohmann::json{{"type", "text"}, {"value", "dmesg output"}};

    DiskInfo disk("sda", GeneralHealth::GOOD, {textProbe});
    emit statusProvider.diskCollectionChanged(info, {disk});

    const auto idx = aal.index(0, 0);
    QStringList data = idx.data(AgentsList::AgentDiskInfoDataRole).toStringList();

    ASSERT_EQ(data.size(), 1);
    // Should be valid JSON, not CSV
    EXPECT_TRUE(data[0].startsWith("{"));
}


TEST(AgentsListTest, diskInfoDataListsProbesFromMostSevere)
{
    IAgentsStatusProviderMock statusProvider;
    AgentsList aal(statusProvider);

    AgentInformation info("Agent", QHostAddress("192.168.1.10"), 1630, AgentInformation::DetectionSource::Hardcoded);
    EXPECT_CALL(statusProvider, observe(info)).Times(1);
    aal.addAgent(info);

    const std::vector<ProbeStatus> probes = {
        {GeneralHealth::GOOD, {{"label", "good 1"}}},
        {GeneralHealth::UNKNOWN, {{"label", "unknown"}}},
        {GeneralHealth::CHECK_STATUS, {{"label", "warning 1"}}},
        {GeneralHealth::BAD, {{"label", "bad"}}},
        {GeneralHealth::GOOD, {{"label", "good 2"}}},
        {GeneralHealth::CHECK_STATUS, {{"label", "warning 2"}}},
    };

    emit statusProvider.diskCollectionChanged(info, {DiskInfo("sda", GeneralHealth::BAD, probes)});

    const QStringList data = aal.index(0, 0).data(AgentsList::AgentDiskInfoDataRole).toStringList();
    ASSERT_EQ(data.size(), 1);

    std::vector<std::string> labels;
    for (const auto& probe : nlohmann::json::parse(data[0].toStdString()).at("probes"))
        labels.push_back(probe.at("label").get<std::string>());

    EXPECT_THAT(labels, testing::ElementsAre("bad", "warning 1", "warning 2", "good 1", "good 2", "unknown"));
}


TEST(AgentsListTest, agentDetectionTypeRoleFetching)
{
    IAgentsStatusProviderMock statusProvider;

    AgentsList aal(statusProvider);

    AgentInformation info1("John Connor", QHostAddress("192.168.1.15"), 1998, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("T-1000", QHostAddress("192.168.1.16"), 1998, AgentInformation::DetectionSource::ZeroConf);

    EXPECT_CALL(statusProvider, observe(info1)).Times(1);
    EXPECT_CALL(statusProvider, observe(info2)).Times(1);

    aal.addAgent(info1);
    aal.addAgent(info2);

    const QModelIndex idx1 = aal.index(0, 0);
    const QModelIndex idx2 = aal.index(1, 0);

    EXPECT_EQ(idx1.data(AgentsList::AgentDetectionTypeRole), static_cast<int>(AgentInformation::DetectionSource::Hardcoded));
    EXPECT_EQ(idx2.data(AgentsList::AgentDetectionTypeRole), static_cast<int>(AgentInformation::DetectionSource::ZeroConf));
}

TEST(AgentsListTest, GetAgentDiskInfoNamesAfterFetch)
{
    IAgentsStatusProviderMock statusProvider;

    AgentsList aal(statusProvider);

    AgentInformation info1("Scorpion", QHostAddress("192.168.1.99"), 1998, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Sub-Zero", QHostAddress("192.168.1.101"), 1998, AgentInformation::DetectionSource::Hardcoded);

    EXPECT_CALL(statusProvider, observe(info1)).Times(1);
    EXPECT_CALL(statusProvider, observe(info2)).Times(1);

    aal.addAgent(info1);
    aal.addAgent(info2);

    QStringList answer1, answer2;

    const QModelIndex idx1 = aal.index(0, 0);
    const QModelIndex idx2 = aal.index(1, 0);

    EXPECT_EQ(idx1.data(AgentsList::AgentDiskInfoNamesRole), answer1);
    EXPECT_EQ(idx2.data(AgentsList::AgentDiskInfoNamesRole), answer2);
}

TEST(AgentsListTest, DiskInfoCollectionUpdateAfterFetch)
{
    IAgentsStatusProviderMock statusProvider;

    AgentsList aal(statusProvider);

    AgentInformation info1("Scorpion", QHostAddress("192.168.1.99"), 1998, AgentInformation::DetectionSource::Hardcoded);
    AgentInformation info2("Sub-Zero", QHostAddress("192.168.1.101"), 1998, AgentInformation::DetectionSource::Hardcoded);

    EXPECT_CALL(statusProvider, observe(info1)).Times(1);
    EXPECT_CALL(statusProvider, observe(info2)).Times(1);

    aal.addAgent(info1);
    aal.addAgent(info2);

    GeneralHealth::Health good = GeneralHealth::GOOD;
    GeneralHealth::Health checkStatus = GeneralHealth::CHECK_STATUS;
    GeneralHealth::Health bad = GeneralHealth::BAD;

    DiskInfo di1a("Disk Numero Uno", good, {});
    DiskInfo di1b("Disk Numero Dos", checkStatus, {});
    DiskInfo di2a("Disk Cif", bad, {});
    DiskInfo di2b("Disk Domestos", checkStatus, {});

    std::vector<DiskInfo> v1, v2;
    v1.push_back(di1a);
    v1.push_back(di1b);
    v2.push_back(di2a);
    v2.push_back(di2b);

    emit statusProvider.diskCollectionChanged(info1, v1);
    emit statusProvider.diskCollectionChanged(info2, v2);

    const QModelIndex idx1 = aal.index(0, 0);
    const QModelIndex idx2 = aal.index(1, 0);

    QStringList answer1, answer2;
    answer1.append("Disk Numero Uno");
    answer1.append("Disk Numero Dos");
    answer2.append("Disk Cif");
    answer2.append("Disk Domestos");

    EXPECT_EQ(idx1.data(AgentsList::AgentDiskInfoNamesRole), answer1);
    EXPECT_EQ(idx2.data(AgentsList::AgentDiskInfoNamesRole), answer2);
}
