simple Scheduler
{
    parameters:
        double schedulingPeriod @unit(ms) = default(1ms);
        int gateSize;
        int nrOfChannels = default(30);
        string algorithm = default("WRR"); // FIXED, RR, WRR, LQ, OS, PF
        int maxBlocksPerUser = default(-1); // -1 = no per-cycle cap (auction stops when 30 PRBs used or queues empty)
        bool dynamicChannel = default(false); // true = draw volatile channel fading each TTI around user[i].linkQuality
        @display("i=block/dispatch");

    gates:
        output txScheduling[gateSize];
        input rxInfo[gateSize];
}