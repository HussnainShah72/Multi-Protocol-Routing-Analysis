package cnet.campus.traffic;

import inet.applications.contract.IApp;

//
// UDP receiver for TrafficGenerator probes; computes end-to-end delay from embedded timestamp.
//
simple TrafficSink like IApp
{
    parameters:
        @class(cnet::TrafficSink);
        @display("i=block/sink");

        string interfaceTableModule = default("^.interfaceTable");

        bool receiveBroadcast = default(false);

        int localPort = default(7000);
        volatile double startTime @unit(s) = default(0s);
        volatile double stopTime @unit(s) = default(200s);

        @signal[packetReceived](type=cPacket);
        @signal[endToEndDelay](type=simtime_t);
        @statistic[rcvdPackets](source=packetReceived; record=count,vector; title="packets received");
        @statistic[e2eDelay](source=endToEndDelay; record=vector(mean); title="end-to-end delay");

    gates:
        input socketIn @labels(UdpCommand/up);
        output socketOut @labels(UdpCommand/down);
}
