#ifndef __SCHED_TST_SOURCE_H_
#define __SCHED_TST_SOURCE_H_

#include <omnetpp.h>

using namespace omnetpp;

class Source : public cSimpleModule
{
  private:
    cMessage *sendMessageEvent;
    double sendingTime; // Mean inter-arrival time (in seconds)

  public:
    Source();
    virtual ~Source();

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
};

#endif