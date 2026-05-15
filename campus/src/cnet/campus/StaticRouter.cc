#include "StaticRouter.h"

// INET packet headers — available because your project links against INET.
// If an include fails for your INET version, comment it out and rely on the
// simplified fallback (packet name) until you locate the correct header.
#include "inet/common/packet/Packet.h"
#include "inet/common/packet/chunk/Chunk.h"
#include "inet/networklayer/ipv4/Ipv4Header_m.h"
#include "inet/networklayer/contract/ipv4/Ipv4Address.h"
#include "inet/linklayer/common/MacAddress.h"
#include "inet/linklayer/ethernet/common/EthernetMacHeader_m.h"

#include <cstdlib>
#include <cstring>

namespace cnet {

Define_Module(StaticRouter);

void StaticRouter::initialize()
{
    packetForwardedSignal = registerSignal("packetForwarded");
    packetDroppedSignal = registerSignal("packetDropped");
    linkUtilizationSignal = registerSignal("linkUtilization");

    loadRoutingTable();

    WATCH(packetsForwarded);
    WATCH(packetsDropped);
    WATCH(packetsDroppedDuringFailure);

    EV_INFO << "[StaticRouter] " << getFullPath() << " initialized with "
            << routingTable.size() << " route(s)." << endl;
}

void StaticRouter::finish()
{
    EV_INFO << "[StaticRouter] " << getFullPath()
            << " FINISH forwarded=" << packetsForwarded
            << " dropped=" << packetsDropped
            << " droppedDuringFailure=" << packetsDroppedDuringFailure << endl;
}

/* ------------------------------------------------------------------ */
/*  Load XML routing table (populated from NED parameter or omnetpp.ini) */
/* ------------------------------------------------------------------ */
void StaticRouter::loadRoutingTable()
{
    omnetpp::cXMLElement *rtElem = par("routingTable").xmlValue();
    if (!rtElem)
        return;

    omnetpp::cXMLElement *child = rtElem->getFirstChild();
    while (child) {
        if (strcmp(child->getTagName(), "route") == 0) {
            const char *dest = child->getAttribute("destination");
            const char *mask = child->getAttribute("netmask");
            const char *port = child->getAttribute("port");

            if (dest && mask && port) {
                RouteEntry re;
                re.destNetwork = parseIpAddress(dest);
                re.subnetMask  = parseIpAddress(mask);
                re.outputPort  = atoi(port);
                routingTable.push_back(re);

                EV_INFO << "[StaticRouter] Loaded route: " << dest
                        << "/" << mask << " -> port " << re.outputPort << endl;
            }
        }
        child = child->getNextSibling();
    }
}

/* ------------------------------------------------------------------ */
/*  Parse dotted-decimal IPv4 into a 32-bit integer (network order)    */
/* ------------------------------------------------------------------ */
uint32_t StaticRouter::parseIpAddress(const char *ip)
{
    int a = 0, b = 0, c = 0, d = 0;
    if (sscanf(ip, "%d.%d.%d.%d", &a, &b, &c, &d) == 4) {
        return (static_cast<uint32_t>(a) << 24)
             | (static_cast<uint32_t>(b) << 16)
             | (static_cast<uint32_t>(c) <<  8)
             |  static_cast<uint32_t>(d);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Count leading ones in a subnet mask                                */
/* ------------------------------------------------------------------ */
int StaticRouter::getPrefixLength(uint32_t mask)
{
    int len = 0;
    for (int i = 31; i >= 0; --i) {
        if (mask & (1u << i))
            ++len;
        else
            break;
    }
    return len;
}

/* ------------------------------------------------------------------ */
/*  Longest Prefix Match — returns true if a route matches destAddr    */
/* ------------------------------------------------------------------ */
bool StaticRouter::longestPrefixMatch(uint32_t destAddr, int &outPort)
{
    int bestPrefix = -1;
    outPort = -1;

    for (const auto &entry : routingTable) {
        if ((destAddr & entry.subnetMask) == (entry.destNetwork & entry.subnetMask)) {
            int prefixLen = getPrefixLength(entry.subnetMask);
            if (prefixLen > bestPrefix) {
                bestPrefix = prefixLen;
                outPort = entry.outputPort;
            }
        }
    }

    return (outPort >= 0);
}

/* ------------------------------------------------------------------ */
/*  Failure window: SE backbone is down from t=60s to t=120s           */
/*  (Only the seRouter's port 0 is the SE-core link.)                */
/* ------------------------------------------------------------------ */
bool StaticRouter::isFailureWindow()
{
    omnetpp::simtime_t now = omnetpp::simTime();
    return (now >= 60.0 && now < 120.0);
}

/* ------------------------------------------------------------------ */
/*  Main message handler — receives a packet, extracts dest IP,        */
/*  does longest-prefix-match, forwards or drops.                    */
/* ------------------------------------------------------------------ */
void StaticRouter::handleMessage(omnetpp::cMessage *msg)
{
    // Only handle packets, not self-messages
    omnetpp::cPacket *pkt = dynamic_cast<omnetpp::cPacket*>(msg);
    if (!pkt) {
        delete msg;
        return;
    }

    // ----------------------------------------------------------------
    // 1) Extract destination IPv4 address.
    //    INET hosts send Ethernet-framed packets (EthernetMacHeader +
    //    Ipv4Header).  We strip the Ethernet header, peek at the IPv4
    //    header, then re-encapsulate with a new Ethernet header on send.
    // ----------------------------------------------------------------
    uint32_t destAddr = 0;
    bool hasDest = false;

    inet::Packet *inetPkt = dynamic_cast<inet::Packet*>(pkt);
    if (inetPkt) {
        // If an Ethernet header is present, pop it so the Ipv4Header
        // becomes the front chunk.  peekAtFront returns nullptr when the
        // type does not match, so this is safe.
        auto ethHeader = inetPkt->peekAtFront<inet::EthernetMacHeader>();
        if (ethHeader) {
            inetPkt->popAtFront<inet::EthernetMacHeader>();
            EV_DETAIL << "[StaticRouter] Stripped Ethernet header" << endl;
        }

        // Now peek at the Ipv4Header
        auto ipv4Header = inetPkt->peekAtFront<inet::Ipv4Header>();
        if (ipv4Header) {
            destAddr = ipv4Header->getDestAddress().getInt();
            hasDest = true;
        }
    }

    // Simplified fallback: packet name like "to-10.0.1.2"
    if (!hasDest) {
        const char *name = pkt->getName();
        if (name && strncmp(name, "to-", 3) == 0) {
            destAddr = parseIpAddress(name + 3);
            hasDest = true;
        }
    }

    // Another fallback: custom parameter on the packet
    if (!hasDest && pkt->hasPar("destAddr")) {
        destAddr = static_cast<uint32_t>(pkt->par("destAddr").longValue());
        hasDest = true;
    }

    // ----------------------------------------------------------------
    // 2) If we still don't know the destination, drop + log.
    // ----------------------------------------------------------------
    if (!hasDest) {
        EV_INFO << "[StaticRouter] " << getFullPath()
                << " t=" << omnetpp::simTime()
                << " DROPPED (cannot extract destination) "
                << "name=" << pkt->getName() << endl;
        delete pkt;
        ++packetsDropped;
        emit(packetDroppedSignal, 1);
        return;
    }

    // ----------------------------------------------------------------
    // 3) Longest Prefix Match on our own forwarding table.
    // ----------------------------------------------------------------
    int outPort = -1;
    bool routeFound = longestPrefixMatch(destAddr, outPort);

    if (!routeFound) {
        EV_INFO << "[StaticRouter] " << getFullPath()
                << " t=" << omnetpp::simTime()
                << " DROPPED (no route) dest="
                << inet::Ipv4Address(destAddr).str()
                << " name=" << pkt->getName() << endl;
        delete pkt;
        ++packetsDropped;
        emit(packetDroppedSignal, 1);
        return;
    }

    // Sanity-check the output port is inside our gate vector
    if (outPort < 0 || outPort >= gateSize("ethg")) {
        EV_INFO << "[StaticRouter] " << getFullPath()
                << " t=" << omnetpp::simTime()
                << " DROPPED (invalid port " << outPort << ") dest="
                << inet::Ipv4Address(destAddr).str() << endl;
        delete pkt;
        ++packetsDropped;
        emit(packetDroppedSignal, 1);
        return;
    }

    // ----------------------------------------------------------------
    // 4) Failure-scenario handling.
    //    In CampusNetwork.ned the first connection of seRouter is:
    //        coreRouter.ethg++ <--> Backbone <--> seRouter.ethg++
    //    Therefore seRouter's ethg[0] is the SE-to-Core link.
    //    During t=[60,120) that link is down — packets using it drop.
    // ----------------------------------------------------------------
    if (strcmp(getName(), "seRouter") == 0 && outPort == 0 && isFailureWindow()) {
        EV_INFO << "[StaticRouter] " << getFullPath()
                << " t=" << omnetpp::simTime()
                << " DROPPED (link failure) dest="
                << inet::Ipv4Address(destAddr).str()
                << " outPort=" << outPort << endl;
        delete pkt;
        ++packetsDropped;
        ++packetsDroppedDuringFailure;
        emit(packetDroppedSignal, 1);
        return;
    }

    // ----------------------------------------------------------------
    // 5) Forward the packet.
    //    Re-encapsulate with a fresh Ethernet header using broadcast
    //    destination MAC.  Every point-to-point link has only one peer,
    //    so the peer interface will accept the broadcast frame.
    // ----------------------------------------------------------------
    if (inetPkt) {
        auto newEth = inet::makeShared<inet::EthernetMacHeader>();
        newEth->setDestAddress(inet::MacAddress::BROADCAST_ADDRESS);
        newEth->setSrcAddress(inet::MacAddress("00-00-00-00-00-01"));
        newEth->setTypeOrLength(0x0800); // ETHERTYPE_IPv4
        inetPkt->insertAtFront(newEth);
    }

    EV_INFO << "[StaticRouter] " << getFullPath()
            << " t=" << omnetpp::simTime()
            << " FORWARD dest=" << inet::Ipv4Address(destAddr).str()
            << " outPort=" << outPort
            << " " << pkt->getName() << endl;

    send(pkt, "ethg$o", outPort);
    ++packetsForwarded;
    emit(packetForwardedSignal, 1);
    emit(linkUtilizationSignal, static_cast<double>(pkt->getByteLength()));
}

} // namespace cnet
