#ifndef CNET_CAMPUS_TRAFFIC_TRAFFICGENERATOR_H
#define CNET_CAMPUS_TRAFFIC_TRAFFICGENERATOR_H

#include "inet/applications/base/ApplicationBase.h"
#include "inet/transportlayer/contract/udp/UdpSocket.h"

namespace cnet {

class TrafficGenerator : public inet::ApplicationBase, public inet::UdpSocket::ICallback
{
  protected:
    enum SelfKind { START = 1, CBR_SEND = 2, BURST_CYCLE = 3, STOP = 4 };

    inet::UdpSocket socket;
    inet::L3Address destAddr;
    int destPort = -1;
    int localPort = -1;

    std::string profile;
    int packetLengthBytes = 0;
    simtime_t sendInterval = SIMTIME_ZERO;
    int burstPacketCount = 10;
    simtime_t burstSilence = SIMTIME_ZERO;

    simtime_t startTime = SIMTIME_ZERO;
    simtime_t stopTime = SIMTIME_ZERO;

    cMessage *timer = nullptr;
    long sequenceNumber = 0;
    long numSent = 0;

    static inet::simsignal_t packetSentSignal;

  protected:
    virtual int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void initialize(int stage) override;
    virtual void handleMessageWhenUp(cMessage *msg) override;
    virtual void finish() override;

    virtual void handleStartOperation(inet::LifecycleOperation *operation) override;
    virtual void handleStopOperation(inet::LifecycleOperation *operation) override;
    virtual void handleCrashOperation(inet::LifecycleOperation *operation) override;

    virtual void socketDataArrived(inet::UdpSocket *socket, inet::Packet *packet) override;
    virtual void socketErrorArrived(inet::UdpSocket *socket, inet::Indication *indication) override;
    virtual void socketClosed(inet::UdpSocket *socket) override;

    void processStart();
    void processStop();
    void sendDatagram();
    void scheduleNextCbr();
    void runBurstCycle();

    void setSocketOptions();

  public:
    TrafficGenerator() {}
    virtual ~TrafficGenerator();
};

} // namespace cnet

#endif
