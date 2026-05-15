package cnet.campus.traffic;

import inet.applications.contract.IApp;

//
// Custom UDP traffic source: CBR or bursty profile (course project — original module).
// Attach to StandardHost via app[].typename; pair with TrafficSink on the app server.
//
simple TrafficGenerator like IApp
{
    parameters:
        @class(cnet::TrafficGenerator);
        @display("i=block/source");

        string interfaceTableModule = default("^.interfaceTable");

        // Profile: "cbr" fixed interval, "burst" = N back-to-back packets then silence.
        string profile = default("cbr");

        int packetLength @unit(B) = default(1000B);
        volatile double sendInterval @unit(s) = default(0.05s); // CBR only

        int burstPacketCount = default(10);   // Burst only
        volatile double burstSilence @unit(s) = default(0.5s); // idle between bursts

        string destAddress;
        int destPort = default(7000);
        int localPort = default(-1);

        volatile double startTime @unit(s) = default(0s);
        volatile double stopTime @unit(s) = default(200s);

        @signal[packetSent](type=cPacket);
        @statistic[sentPackets](source=packetSent; record=count,vector; title="packets sent");

    gates:
        input socketIn @labels(UdpCommand/up);
        output socketOut @labels(UdpCommand/down);
}
