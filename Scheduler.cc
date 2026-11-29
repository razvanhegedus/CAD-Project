#include "Scheduler.h"
#include <algorithm>
#include <cmath>

Define_Module(Scheduler);

Scheduler::Scheduler()
{
    selfMsg = nullptr;
}

Scheduler::~Scheduler()
{
    cancelAndDelete(selfMsg);
}

void Scheduler::initialize()
{
    NrUsers = par("gateSize").intValue();
    NrOfChannels = par("nrOfChannels").intValue();
    schedulingPeriodSec = par("schedulingPeriod").doubleValueInUnit("s");
    algorithm = par("algorithm").stdstringValue();
    maxBlocksPerUser = par("maxBlocksPerUser").intValue();
    dynamicChannel = par("dynamicChannel").boolValue();

    q.assign(NrUsers, 0);
    NrBlocks.assign(NrUsers, 0);
    userWeights.assign(NrUsers, 1);
    linkQuality.assign(NrUsers, 1.0);
    // Initialize slightly negative so at t = 0 all users have equal positive wait time (0.001s)
    lastServed.assign(NrUsers, SimTime(-1, SIMTIME_MS));

    cModule *net = getParentModule();
    for (int i = 0; i < NrUsers; i++) {
        cModule *u = net->getSubmodule("user", i);
        if (u != nullptr) {
            userWeights[i] = u->par("weight").intValue();
            linkQuality[i] = u->par("linkQuality").doubleValue();
        }
    }

    selfMsg = new cMessage("selfMsg");
    scheduleAt(simTime() + schedulingPeriodSec, selfMsg);
}

void Scheduler::handleMessage(cMessage *msg)
{
    // Case 1: Queue length update arrived from user[i].myqq
    if (msg != selfMsg) {
        int i = msg->getArrivalGate()->getIndex();
        if (i >= 0 && i < NrUsers) {
            q[i] = (int)msg->par("ql_info").longValue();
            EV << "Update: q[" << i << "] = " << q[i] << endl;
        }
        delete msg;
        return;
    }

    // Case 2: 1 ms TTI Scheduling Tick (msg == selfMsg)
    std::fill(NrBlocks.begin(), NrBlocks.end(), 0);
    simtime_t tNow = simTime();

    // Optional time-varying channel quality around each user's baseline r[i]
    std::vector<double> currentR = linkQuality;
    if (dynamicChannel) {
        for (int i = 0; i < NrUsers; i++) {
            currentR[i] = std::max(0.1, normal(linkQuality[i], 0.25 * linkQuality[i]));
        }
    }

    if (algorithm == "FIXED") {
        // Non-work-conserving static split: B / K PRBs per user regardless of queue length
        int fixedShare = NrOfChannels / NrUsers;
        int remainder = NrOfChannels % NrUsers;
        for (int i = 0; i < NrUsers; i++) {
            int grant = fixedShare + (i < remainder ? 1 : 0);
            // User can only transmit packets actually present in its queue (unused PRBs are wasted)
            NrBlocks[i] = std::min(q[i], grant);
            if (NrBlocks[i] > 0) {
                lastServed[i] = tNow;
            }
        }
    }
    else {
        // Work-conserving Per-RB Auction across B = NrOfChannels PRBs
        std::vector<int> remQ = q;

        for (int rb = 0; rb < NrOfChannels; rb++) {
            int bestUser = -1;
            double bestBid = -1.0;

            for (int i = 0; i < NrUsers; i++) {
                if (remQ[i] <= 0)
                    continue;
                if (maxBlocksPerUser > 0 && NrBlocks[i] >= maxBlocksPerUser)
                    continue;

                double waitTime = (tNow - lastServed[i]).dbl();
                double bid = 0.0;

                if (algorithm == "RR") {
                    bid = waitTime;
                } else if (algorithm == "WRR") {
                    bid = waitTime * userWeights[i];
                } else if (algorithm == "LQ") {
                    bid = (double)remQ[i] * userWeights[i];
                } else if (algorithm == "OS") {
                    bid = currentR[i];
                } else if (algorithm == "PF") {
                    bid = waitTime * userWeights[i] * currentR[i];
                } else {
                    // Fallback to WRR if unknown string
                    bid = waitTime * userWeights[i];
                }

                if (bid > bestBid) {
                    bestBid = bid;
                    bestUser = i;
                }
            }

            // Stop early if all queues are empty (or all eligible users hit cap)
            if (bestUser == -1) {
                break;
            }

            NrBlocks[bestUser]++;
            remQ[bestUser]--;
            lastServed[bestUser] = tNow;
        }
    }

    // Dispatch scheduling grants and update Scheduler's internal queue tracking
    for (int i = 0; i < NrUsers; i++) {
        if (NrBlocks[i] > 0) {
            cMessage *cmd = new cMessage("cmd");
            cmd->addPar("nrBlocks");
            cmd->par("nrBlocks").setLongValue(NrBlocks[i]);
            send(cmd, "txScheduling", i);

            q[i] = std::max(0, q[i] - NrBlocks[i]);
        }
    }

    scheduleAt(simTime() + schedulingPeriodSec, selfMsg);
}
