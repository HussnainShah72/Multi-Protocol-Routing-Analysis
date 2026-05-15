package cnet.campus;

import inet.common.scenario.ScenarioManager;
import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;
import inet.node.inet.Router;
import inet.node.inet.StandardHost;
import ned.DatarateChannel;

//
// Campus topology (one NED for Static / RIP / OSPF scenarios — parameters differ in omnetpp.ini).
// Backbone: core <-> dept routers. Access: dept router <-> three hosts. Servers on core.
//
network CampusNetwork
{
    parameters:
        string routerType = default("inet.node.inet.Router");
        string hostType = default("inet.node.inet.StandardHost");
        @display("bgb=1200,800");

    types:
        channel Backbone extends DatarateChannel
        {
            datarate = default(100Mbps);
            delay = default(2ms);
            per = default(0.001); // 0.1% packet error (assignment)
        }
        channel Access extends DatarateChannel
        {
            datarate = default(10Mbps);
            delay = default(1ms);
            per = default(0);
        }
        channel ServerLink extends DatarateChannel
        {
            datarate = default(100Mbps);
            delay = default(1ms);
            per = default(0);
        }

    submodules:
        configurator: Ipv4NetworkConfigurator {
            @display("p=80,40;is=s");
        }
        scenarioManager: ScenarioManager {
            @display("p=200,40;is=s");
        }

        coreRouter: <routerType> {
            @display("p=600,300;is=vl");
        }
        seRouter: <routerType> {
            @display("p=350,200;is=vl");
        }
        eeRouter: <routerType> {
            @display("p=600,200;is=vl");
        }
        bbaRouter: <routerType> {
            @display("p=850,200;is=vl");
        }
        adminRouter: <routerType> {
            @display("p=600,450;is=vl");
        }

        dnsServer: <hostType> {
            @display("p=850,300;is=vl");
        }
        appServer: <hostType> {
            @display("p=850,380;is=vl");
        }

        seHost[3]: <hostType> {
            @display("p=150,150,r,150");
        }
        eeHost[3]: <hostType> {
            @display("p=150,250,r,150");
        }
        bbaHost[3]: <hostType> {
            @display("p=150,350,r,150");
        }
        adminHost[3]: <hostType> {
            @display("p=150,450,r,150");
        }

    connections allowunconnected:
        coreRouter.ethg++ <--> Backbone <--> seRouter.ethg++;
        coreRouter.ethg++ <--> Backbone <--> eeRouter.ethg++;
        coreRouter.ethg++ <--> Backbone <--> bbaRouter.ethg++;
        coreRouter.ethg++ <--> Backbone <--> adminRouter.ethg++;

        coreRouter.ethg++ <--> ServerLink <--> dnsServer.ethg++;
        coreRouter.ethg++ <--> ServerLink <--> appServer.ethg++;

        for i=0..sizeof(seHost)-1 {
            seRouter.ethg++ <--> Access <--> seHost[i].ethg++;
        }
        for i=0..sizeof(eeHost)-1 {
            eeRouter.ethg++ <--> Access <--> eeHost[i].ethg++;
        }
        for i=0..sizeof(bbaHost)-1 {
            bbaRouter.ethg++ <--> Access <--> bbaHost[i].ethg++;
        }
        for i=0..sizeof(adminHost)-1 {
            adminRouter.ethg++ <--> Access <--> adminHost[i].ethg++;
        }
}
