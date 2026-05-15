package cnet.campus;

simple StaticRouter
{
    parameters:
        int numPorts = default(4);
        string ipAddress = default("10.0.0.1");
        xml routingTable = default(xml("<routingTable/>"));
        @display("i=block/routing");
        @signal[packetForwarded](type=long);
        @signal[packetDropped](type=long);
        @signal[linkUtilization](type=double);
        @statistic[packetForwarded](title="packets forwarded"; source=packetForwarded; record=count,sum,vector);
        @statistic[packetDropped](title="packets dropped"; source=packetDropped; record=count,sum,vector);
        @statistic[linkUtilization](title="link utilization"; source=linkUtilization; record=mean,vector);
    gates:
        inout ethg[numPorts];
}
