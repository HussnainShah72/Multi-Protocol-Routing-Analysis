#ifndef CNET_CAMPUS_TRAFFIC_TRAFFICSINK_H
#define CNET_CAMPUS_TRAFFIC_TRAFFICSINK_H

#include "TrafficProbe.h"
#include "inet/applications/base/ApplicationBase.h"
#include "inet/transportlayer/contract/udp/UdpSocket.h"

namespace cnet {

class TrafficSink : public inet::ApplicationBase, public inet::UdpSocket::ICallback
{
  protected:
    enum SelfKind { START = 1, STOP = 2 };

    inet::UdpSocket socket;
    int localPort = -1;
    simtime_t startTime = SIMTIME_ZERO;
    simtime_t stopTime = SIMTIME_ZERO;

    cMessage *timer = nullptr;
    long numReceived = 0;

    static inet::simsignal_t packetReceivedSignal;
    static inet::simsignal_t endToEndDelaySignal;

  protected:
    virtual int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void initialize(int stage) override;
    virtual void handleMessageWhenUp(cMessage *msg) override;
    virtual void finish() override;
    virtual void refreshDisplay() const override;

    virtual void handleStartOperation(inet::LifecycleOperation *operation) override;
    virtual void handleStopOperation(inet::LifecycleOperation *operation) override;
    virtual void handleCrashOperation(inet::LifecycleOperation *operation) override;

    virtual void socketDataArrived(inet::UdpSocket *socket, inet::Packet *packet) override;
    virtual void socketErrorArrived(inet::UdpSocket *socket, inet::Indication *indication) override;
    virtual void socketClosed(inet::UdpSocket *socket) override;

    void processStart();
    void processStop();
    void processPacket(inet::Packet *pk);
    void setSocketOptions();

  public:
    TrafficSink() {}
    virtual ~TrafficSink();
};

} // namespace cnet

#endif
