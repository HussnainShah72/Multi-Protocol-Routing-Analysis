#include "TrafficSink.h"

#include "inet/common/ModuleAccess.h"
#include "inet/common/packet/Packet.h"
#include "inet/common/packet/chunk/BytesChunk.h"
#include "inet/networklayer/common/L3AddressResolver.h"
#include "inet/transportlayer/contract/udp/UdpCommand_m.h"

#include <cstring>
#include <string>

namespace cnet {

inet::simsignal_t TrafficSink::packetReceivedSignal = registerSignal("packetReceived");
inet::simsignal_t TrafficSink::endToEndDelaySignal = registerSignal("endToEndDelay");

Define_Module(TrafficSink);

TrafficSink::~TrafficSink()
{
    cancelAndDelete(timer);
}

void TrafficSink::initialize(int stage)
{
    ApplicationBase::initialize(stage);

    if (stage == inet::INITSTAGE_LOCAL) {
        timer = new cMessage("tgSinkTimer");
        numReceived = 0;
        WATCH(numReceived);

        localPort = par("localPort");
        startTime = par("startTime");
        stopTime = par("stopTime");
        if (stopTime >= SIMTIME_ZERO && stopTime < startTime)
            throw cRuntimeError("TrafficSink: stopTime < startTime");
    }
}

void TrafficSink::handleMessageWhenUp(cMessage *msg)
{
    if (msg->isSelfMessage()) {
        ASSERT(msg == timer);
        switch (timer->getKind()) {
            case START:
                processStart();
                break;
            case STOP:
                processStop();
                break;
            default:
                throw cRuntimeError("TrafficSink: invalid timer kind %d", (int)timer->getKind());
        }
    }
    else if (msg->arrivedOn("socketIn")) {
        socket.processMessage(msg);
    }
    else {
        throw cRuntimeError("TrafficSink: unknown gate %s", msg->getArrivalGate()->getFullName());
    }
}

void TrafficSink::setSocketOptions()
{
    bool receiveBroadcast = par("receiveBroadcast");
    if (receiveBroadcast)
        socket.setBroadcast(true);

    inet::MulticastGroupList mgl = getModuleFromPar(par("interfaceTableModule"), this)->collectMulticastGroups();
    socket.joinLocalMulticastGroups(mgl);
    socket.setCallback(this);
}

void TrafficSink::processStart()
{
    socket.setOutputGate(gate("socketOut"));
    socket.bind(localPort);
    setSocketOptions();

    if (stopTime >= SIMTIME_ZERO) {
        timer->setKind(STOP);
        scheduleAt(stopTime, timer);
    }
}

void TrafficSink::processStop()
{
    socket.close();
}

void TrafficSink::socketDataArrived(inet::UdpSocket *, inet::Packet *packet)
{
    processPacket(packet);
}

void TrafficSink::socketErrorArrived(inet::UdpSocket *, inet::Indication *indication)
{
    EV_WARN << "TrafficSink ignoring UDP error: " << indication->getName() << endl;
    delete indication;
}

void TrafficSink::socketClosed(inet::UdpSocket *)
{
    if (operationalState == inet::State::STOPPING_OPERATION)
        startActiveOperationExtraTimeOrFinish(par("stopOperationExtraTime"));
}

void TrafficSink::refreshDisplay() const
{
    ApplicationBase::refreshDisplay();
    std::string buf = "rcvd: " + std::to_string(numReceived);
    getDisplayString().setTagArg("t", 0, buf.c_str());
}

void TrafficSink::finish()
{
    ApplicationBase::finish();
    EV_INFO << getFullPath() << ": received " << numReceived << " probes" << endl;
}

void TrafficSink::processPacket(inet::Packet *pk)
{
    const auto& chunk = pk->peekAtBack<inet::BytesChunk>(pk->getTotalLength());
    if (chunk == nullptr || chunk->getChunkLength() < inet::B(sizeof(TrafficProbePayload))) {
        EV_WARN << "TrafficSink: short or empty payload, dropping" << endl;
        delete pk;
        return;
    }

    TrafficProbePayload probe;
    std::memcpy(&probe, chunk->getBytes().data(), sizeof(probe));
    if (probe.magic != 0x54474B59) {
        EV_WARN << "TrafficSink: bad magic, dropping" << endl;
        delete pk;
        return;
    }

    simtime_t sentTime = SimTime(probe.sendTimeSec);
    simtime_t e2e = simTime() - sentTime;
    if (e2e < SIMTIME_ZERO)
        e2e = SIMTIME_ZERO;

    emit(packetReceivedSignal, pk);
    emit(endToEndDelaySignal, e2e);

    EV_INFO << "[TG] RECV seq=" << probe.sequenceNumber << " bytes=" << pk->getTotalLength()
            << " e2e=" << e2e << " t=" << simTime() << endl;

    delete pk;
    numReceived++;
}

void TrafficSink::handleStartOperation(inet::LifecycleOperation *)
{
    simtime_t t = std::max(startTime, simTime());
    if ((stopTime < SIMTIME_ZERO) || (t < stopTime) || (t == stopTime && startTime == stopTime)) {
        timer->setKind(START);
        scheduleAt(t, timer);
    }
}

void TrafficSink::handleStopOperation(inet::LifecycleOperation *)
{
    cancelEvent(timer);
    socket.close();
    delayActiveOperationFinish(par("stopOperationTimeout"));
}

void TrafficSink::handleCrashOperation(inet::LifecycleOperation *operation)
{
    cancelEvent(timer);
    if (operation->getRootModule() != getContainingNode(this))
        socket.destroy();
}

} // namespace cnet
