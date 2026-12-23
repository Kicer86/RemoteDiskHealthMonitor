
add_executable(agentTests
    DiscStatusCalculatorTests.cpp
    DiskTests.cpp
    DmesgParserTests.cpp
    LinuxDiskCollectorTests.cpp
    LsblkOutputParserTests.cpp
    OutputParsersUtilsTests.cpp
    SmartCtlOutputParserTests.cpp
    SmartHealthAnalyzerTests.cpp
    VendorProfileTests.cpp
    ${PROJECT_SOURCE_DIR}/src/agent/Disk.cpp
    ${PROJECT_SOURCE_DIR}/src/agent/DiscStatusCalculator.cpp
    ${PROJECT_SOURCE_DIR}/src/agent/OutputParsersUtils.cpp
    ${PROJECT_SOURCE_DIR}/src/agent/SmartHealthAnalyzer.cpp
    ${PROJECT_SOURCE_DIR}/src/agent/linux/DmesgParser.cpp
    ${PROJECT_SOURCE_DIR}/src/agent/linux/LinuxDiskCollector.cpp
    ${PROJECT_SOURCE_DIR}/src/agent/linux/LsblkOutputParser.cpp
    ${PROJECT_SOURCE_DIR}/src/agent/linux/SmartCtlOutputParser.cpp
    IPartitionsManagerMock.h
    IProbeMock.h
    ISmartReaderMock.h
    DiskMock.h)

# Btrfs support uses POSIX API and is not a part of the Windows agent
if(NOT WIN32)
    target_sources(agentTests
        PRIVATE
            BtrfsDetectorTests.cpp
            BtrfsScrubProbeTests.cpp
            BtrfsScrubStatusReaderTests.cpp
            ${PROJECT_SOURCE_DIR}/src/agent/linux/BtrfsDetector.cpp
            ${PROJECT_SOURCE_DIR}/src/agent/linux/BtrfsScrubProbe.cpp
            ${PROJECT_SOURCE_DIR}/src/agent/linux/BtrfsScrubStatusReader.cpp
            IBtrfsScrubStatusReaderMock.h
    )
endif()

target_include_directories(agentTests
    PRIVATE
    ${PROJECT_SOURCE_DIR}/src/agent
    ${PROJECT_SOURCE_DIR}/src
)

target_link_libraries(agentTests
    common
    gmock_main
)

add_test(
    NAME agentTests
    COMMAND agentTests
)
