#ifndef __SCHED_TST_SINK_H_
#define __SCHED_TST_SINK_H_

#include <vector>
#include <omnetpp.h>

using namespace omnetpp;

class Sink : public cSimpleModule
{
  private:
    simsignal_t lifetimeSignal;
    int nrUsers;
    std::vector<int> userWeights;

    cStdDev systemStats;
    cStdDev hpStats;
    cStdDev mpStats;
    cStdDev lpStats;
    std::vector<cStdDev> userStats;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;
};

#endif
