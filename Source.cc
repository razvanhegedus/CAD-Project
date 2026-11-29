#include "Source.h"

Define_Module(Source);

Source::Source()
{
    sendMessageEvent = nullptr;
    sendingTime = 0.01;
}

Source::~Source()
{
    cancelAndDelete(sendMessageEvent);
}

void Source::initialize()
{
    if (par("useLoadFormula").boolValue()) {
        // Read system parameters from top-level RadioSch2 network (user -> RadioSch2)
        cModule *net = getParentModule()->getParentModule();
        int usersCount = net->par("usersCount").intValue();
        int nrOfChannels = net->par("nrOfChannels").intValue();
        double schedulingPeriod = net->par("schedulingPeriod").doubleValueInUnit("s"); // in seconds (1ms = 0.001s)
        double networkLoad = net->par("networkLoad").doubleValue();

        // PacketLength = 1 PRB, nrPackets = 1 per arrival
        sendingTime = (usersCount * 1.0 * schedulingPeriod) / (networkLoad * nrOfChannels);
    } else {
        sendingTime = par("sendIaTime").doubleValue();
    }

    sendMessageEvent = new cMessage("sendMessageEvent");
    // Stagger initial arrivals exponentially so all K users don't burst at t = 0
    scheduleAt(simTime() + exponential(sendingTime), sendMessageEvent);
}

void Source::handleMessage(cMessage *msg)
{
    ASSERT(msg == sendMessageEvent);

    // Create 1 data packet (creationTime is automatically stamped by OMNeT++ right now)
    cMessage *job = new cMessage("job");
    send(job, "txPackets");

    // Schedule next arrival using exponential inter-arrival time
    scheduleAt(simTime() + exponential(sendingTime), sendMessageEvent);
}
