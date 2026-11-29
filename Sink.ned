simple Sink
{
    parameters:
        int gateSize;
        @display("i=block/sink");
        @signal[lifetime](type="simtime_t");
        @statistic[lifetime](title="packet end-to-end delay"; unit=s; record=vector,stats; interpolationmode=none);

    gates:
        input rxPackets[gateSize];
}