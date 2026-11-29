import User;
import Sink;
import Scheduler;

network RadioSch2
{
    parameters:
        int usersCount = default(10);
        int nrOfChannels = default(30);
        double schedulingPeriod @unit(ms) = default(1ms);
        double networkLoad = default(0.5);
        string algorithm = default("WRR"); // FIXED, RR, WRR, LQ, OS, PF

    submodules:
        scheduler: Scheduler {
            gateSize = parent.usersCount;
            nrOfChannels = parent.nrOfChannels;
            schedulingPeriod = parent.schedulingPeriod;
            algorithm = parent.algorithm;
            @display("p=220,60");
        }
        sink: Sink {
            gateSize = parent.usersCount;
            @display("p=220,260");
        }
        user[usersCount]: User {
            @display("p=80,160,c,45");
        }

    connections:
        for i = 0..usersCount - 1 {
            scheduler.txScheduling[i] --> user[i].rxScheduling;
            user[i].txPackets --> sink.rxPackets[i];
            user[i].txInfo --> scheduler.rxInfo[i];
        }
}