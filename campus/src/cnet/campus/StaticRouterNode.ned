package cnet.campus;

// StaticRouterNode — compound module that wraps our StaticRouter simple module.
// This lets us drop it into CampusNetwork.ned in place of INET's Router.
//
// Architecture (per port):
//   ethg (external) <--> StaticRouter.ethg (internal)
//   The StaticRouter receives whatever the link layer sends up,
//   makes a forwarding decision, and sends back down.
//
// For a fully INET-integrated build you may want to add EthernetInterface
// submodules here and connect them between ethg and StaticRouter.  The
// pass-through version below is the simplest student-project starting point.

module StaticRouterNode
{
    parameters:
        @display("i=abstract/router;bgb=400,200");
        int numEthInterfaces = default(4);
    gates:
        inout ethg[numEthInterfaces];
    submodules:
        router: StaticRouter {
            numPorts = parent.numEthInterfaces;
            @display("p=200,100");
        }
    connections:
        for i=0..numEthInterfaces-1 {
            ethg$i[i] --> router.ethg$i[i];
            router.ethg$o[i] --> ethg$o[i];
        }
}
