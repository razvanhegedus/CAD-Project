#ifndef __SCHED_TST_SCHEDULER_H_
#define __SCHED_TST_SCHEDULER_H_

#include <string>
#include <vector>
#include <omnetpp.h>

using namespace omnetpp;

class Scheduler : public cSimpleModule
{
  private:
    cMessage *selfMsg;
    int NrUsers;
    int NrOfChannels;
    double schedulingPeriodSec;
    std::string algorithm;
    int maxBlocksPerUser;
    bool dynamicChannel;

    std::vector<int> q;               // Current queue length reported by each user
    std::vector<int> NrBlocks;        // PRBs allocated to each user in current TTI
    std::vector<int> userWeights;     // W[i]
    std::vector<double> linkQuality;  // r[i]
    std::vector<simtime_t> lastServed;// t_last_served[i]

  public:
    Scheduler();
    virtual ~Scheduler();

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
};

#endif
