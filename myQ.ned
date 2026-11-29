simple MyQ
{
    parameters:
        @display("i=block/queue");

    gates:
        input rxScheduling;
        input rxPackets;
        output txPackets;
        output txInfo;
}