#ifndef CNET_CAMPUS_STATICROUTER_H
#define CNET_CAMPUS_STATICROUTER_H

#include <omnetpp.h>
#include <vector>

namespace cnet {

struct RouteEntry {
    uint32_t destNetwork;
    uint32_t subnetMask;
    int outputPort;
};

class StaticRouter : public omnetpp::cSimpleModule
{
  protected:
    std::vector<RouteEntry> routingTable;

    omnetpp::simsignal_t packetForwardedSignal;
    omnetpp::simsignal_t packetDroppedSignal;
    omnetpp::simsignal_t linkUtilizationSignal;

    long packetsForwarded = 0;
    long packetsDropped = 0;
    long packetsDroppedDuringFailure = 0;

    // Core forwarding helpers (original code — not INET)
    virtual void loadRoutingTable();
    virtual bool longestPrefixMatch(uint32_t destAddr, int &outPort);
    virtual uint32_t parseIpAddress(const char *ip);
    virtual int getPrefixLength(uint32_t mask);
    virtual bool isFailureWindow();

    // OMNeT++ overrides
    virtual void initialize() override;
    virtual void handleMessage(omnetpp::cMessage *msg) override;
    virtual void finish() override;

  public:
    StaticRouter() {}
    virtual ~StaticRouter() {}
};

} // namespace cnet

#endif
