#pragma once

#include <gmock/gmock.h>

#include "linux/IBtrfsScrubStatusReader.h"

class IBtrfsScrubStatusReaderMock : public IBtrfsScrubStatusReader
{
public:
    MOCK_METHOD(BtrfsScrubStatus, Read, (const std::string&), (override));
};
