#include "myQ.h"

Define_Module(MyQ);

void MyQ::initialize()
{
    queue.setName("queue");
}

void MyQ::handleMessage(cMessage *msg)
{
    if (msg->arrivedOn("rxPackets")) {
        // 1. New packet arrived from Source: enqueue and notify Scheduler of new queue length
        queue.insert(msg);
        int ql = queue.getLength();

        cMessage *qInfo = new cMessage("qInfo");
        qInfo->addPar("ql_info");
        qInfo->par("ql_info").setLongValue(ql);

        int i = getParentModule()->getIndex();
        EV << "User[" << i << "] arrival -> ql = " << ql << endl;
        send(qInfo, "txInfo");
    }
    else if (msg->arrivedOn("rxScheduling")) {
        // 2. Scheduling grant arrived from Scheduler: pop at most nrBlocks packets
        int nrOfRadioBlocks = (int)msg->par("nrBlocks").longValue();
        delete msg;

        for (int j = 0; j < nrOfRadioBlocks && !queue.isEmpty(); j++) {
            cMessage *pkt = (cMessage *)queue.pop();
            send(pkt, "txPackets");
        }
    }
}
