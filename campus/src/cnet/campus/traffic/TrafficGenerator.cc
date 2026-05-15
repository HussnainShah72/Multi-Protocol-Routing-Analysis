#include "TrafficGenerator.h"
#include "TrafficProbe.h"

#include "inet/common/ModuleAccess.h"
#include "inet/common/packet/Packet.h"
#include "inet/common/packet/chunk/BytesChunk.h"
#include "inet/networklayer/common/L3AddressResolver.h"
#include "inet/transportlayer/contract/udp/UdpCommand_m.h"

#include <cstring>
#include <sstream>
#include <vector>

namespace cnet {

inet::simsignal_t TrafficGenerator::packetSentSignal = registerSignal("packetSent");

Define_Module(TrafficGenerator);

TrafficGenerator::~TrafficGenerator()
{
    cancelAndDelete(timer);
}

void TrafficGenerator::initialize(int stage)
{
    ApplicationBase::initialize(stage);

    if (stage == inet::INITSTAGE_LOCAL) {
        timer = new cMessage("tgTimer");
        WATCH(numSent);
        WATCH(sequenceNumber);

        profile = par("profile").stdstringValue();
        packetLengthBytes = par("packetLength").intValue();
        if (packetLengthBytes < (int)sizeof(TrafficProbePayload))
            throw cRuntimeError("packetLength must be >= sizeof(TrafficProbePayload) (%zu B)", sizeof(TrafficProbePayload));

        sendInterval = par("sendInterval");
        burstPacketCount = par("burstPacketCount");
        burstSilence = par("burstSilence");

        destPort = par("destPort");
        localPort = par("localPort");
        startTime = par("startTime");
        stopTime = par("stopTime");

        const char *dest = par("destAddress");
        inet::L3AddressResolver().tryResolve(dest, destAddr);
        if (destAddr.isUnspecified())
            throw cRuntimeError("TrafficGenerator: cannot resolve destAddress: %s", dest);
    }
}

void TrafficGenerator::finish()
{
    ApplicationBase::finish();
    EV_INFO << getFullPath() << ": sent " << numSent << " UDP probes" << endl;
}

void TrafficGenerator::handleMessageWhenUp(cMessage *msg)
{
    if (msg->isSelfMessage()) {
        ASSERT(msg == timer);
        switch (msg->getKind()) {
            case START:
                processStart();
                break;
            case CBR_SEND:
                if (stopTime > SIMTIME_ZERO && simTime() > stopTime) {
                    processStop();
                }
                else {
                    sendDatagram();
                    scheduleNextCbr();
                }
                break;
            case BURST_CYCLE:
                if (stopTime > SIMTIME_ZERO && simTime() > stopTime) {
                    processStop();
                }
                else {
                    runBurstCycle();
                    timer->setKind(BURST_CYCLE);
                    scheduleAt(simTime() + burstSilence, timer);
                }
                break;
            case STOP:
                processStop();
                break;
            default:
                throw cRuntimeError("TrafficGenerator: unknown self-message kind %d", (int)msg->getKind());
        }
    }
    else if (msg->arrivedOn("socketIn")) {
        socket.processMessage(msg);
    }
    else {
        throw cRuntimeError("TrafficGenerator: unknown incoming gate %s", msg->getArrivalGate()->getFullName());
    }
}

void TrafficGenerator::setSocketOptions()
{
    socket.setCallback(this);
}

void TrafficGenerator::processStart()
{
    socket.setOutputGate(gate("socketOut"));
    socket.bind(localPort < 0 ? inet::L3Address() : inet::L3Address(), localPort);
    setSocketOptions();

    if (profile == "cbr" || profile == "CBR") {
        if (stopTime > SIMTIME_ZERO && simTime() >= stopTime) {
            processStop();
            return;
        }
        sendDatagram();
        scheduleNextCbr();
    }
    else if (profile == "burst" || profile == "BURST") {
        if (stopTime > SIMTIME_ZERO && simTime() >= stopTime) {
            processStop();
            return;
        }
        runBurstCycle();
        timer->setKind(BURST_CYCLE);
        scheduleAt(simTime() + burstSilence, timer);
    }
    else {
        throw cRuntimeError("TrafficGenerator: unknown profile=%s (use cbr or burst)", profile.c_str());
    }
}

void TrafficGenerator::processStop()
{
    socket.close();
}

void TrafficGenerator::scheduleNextCbr()
{
    if (stopTime > SIMTIME_ZERO && simTime() + sendInterval >= stopTime) {
        timer->setKind(STOP);
        scheduleAt(stopTime, timer);
    }
    else {
        timer->setKind(CBR_SEND);
        scheduleAt(simTime() + sendInterval, timer);
    }
}

void TrafficGenerator::runBurstCycle()
{
    for (int i = 0; i < burstPacketCount; ++i) {
        if (stopTime > SIMTIME_ZERO && simTime() > stopTime)
            break;
        sendDatagram();
    }
}

void TrafficGenerator::sendDatagram()
{
    std::vector<uint8_t> bytes(packetLengthBytes, 0);
    TrafficProbePayload probe;
    probe.magic = 0x54474B59;
    probe.sequenceNumber = (uint32_t)sequenceNumber;
    probe.sendTimeSec = SIMTIME_DBL(simTime());
    std::memcpy(bytes.data(), &probe, sizeof(probe));

    std::ostringstream name;
    name << "TG-" << sequenceNumber;
    inet::Packet *packet = new inet::Packet(name.str().c_str());
    const auto& chunk = inet::makeShared<inet::BytesChunk>(bytes.data(), bytes.size());
    packet->insertAtBack(chunk);

    emit(packetSentSignal, packet);
    socket.sendTo(packet, destAddr, destPort);

    EV_INFO << "[TG] SEND seq=" << sequenceNumber << " dst=" << destAddr.str()
            << " bytes=" << packetLengthBytes << " t=" << simTime() << endl;

    sequenceNumber++;
    numSent++;
}

void TrafficGenerator::socketDataArrived(inet::UdpSocket *, inet::Packet *pkt)
{
    delete pkt;
}

void TrafficGenerator::socketErrorArrived(inet::UdpSocket *, inet::Indication *indication)
{
    EV_WARN << "TrafficGenerator ignoring UDP error: " << indication->getName() << endl;
    delete indication;
}

void TrafficGenerator::socketClosed(inet::UdpSocket *)
{
    if (operationalState == inet::State::STOPPING_OPERATION)
        startActiveOperationExtraTimeOrFinish(par("stopOperationExtraTime"));
}

void TrafficGenerator::handleStartOperation(inet::LifecycleOperation *)
{
    simtime_t t = std::max(startTime, simTime());
    if ((stopTime < SIMTIME_ZERO) || (t < stopTime) || (t == stopTime && startTime == stopTime)) {
        timer->setKind(START);
        scheduleAt(t, timer);
    }
}

void TrafficGenerator::handleStopOperation(inet::LifecycleOperation *)
{
    cancelEvent(timer);
    socket.close();
    delayActiveOperationFinish(par("stopOperationTimeout"));
}

void TrafficGenerator::handleCrashOperation(inet::LifecycleOperation *operation)
{
    cancelEvent(timer);
    if (operation->getRootModule() != getContainingNode(this))
        socket.destroy();
}

} // namespace cnet
