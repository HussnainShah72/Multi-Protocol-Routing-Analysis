#ifndef CNET_CAMPUS_TRAFFIC_TRAFFICPROBE_H
#define CNET_CAMPUS_TRAFFICPROBE_H

#include <cstdint>

namespace cnet {

// Binary UDP payload shared by TrafficGenerator and TrafficSink (original to this project).
struct TrafficProbePayload
{
    uint32_t magic;       // 0x54474B59 "TGKY" — sanity check on receive
    uint32_t sequenceNumber;
    double sendTimeSec;   // SIMTIME_DBL at sender
};

} // namespace cnet

#endif
