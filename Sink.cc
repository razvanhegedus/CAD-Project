#include "Sink.h"

Define_Module(Sink);

void Sink::initialize()
{
    lifetimeSignal = registerSignal("lifetime");
    nrUsers = par("gateSize").intValue();

    userWeights.resize(nrUsers, 1);
    userStats.resize(nrUsers);

    cModule *net = getParentModule();
    for (int i = 0; i < nrUsers; i++) {
        cModule *u = net->getSubmodule("user", i);
        if (u != nullptr) {
            userWeights[i] = u->par("weight").intValue();
        }
        std::string statName = "user_" + std::to_string(i) + "_delay";
        userStats[i].setName(statName.c_str());
    }

    systemStats.setName("system_delay");
    hpStats.setName("HP_delay");
    mpStats.setName("MP_delay");
    lpStats.setName("LP_delay");
}

void Sink::handleMessage(cMessage *msg)
{
    simtime_t lifetime = simTime() - msg->getCreationTime();
    double delaySec = lifetime.dbl();
    int userIdx = msg->getArrivalGate()->getIndex();

    // 1. Record global & per-user statistics
    systemStats.collect(delaySec);
    if (userIdx >= 0 && userIdx < nrUsers) {
        userStats[userIdx].collect(delaySec);

        // 2. Record per-priority-class statistics (HP: W >= 6, MP: W == 2, LP: W == 1)
        int w = userWeights[userIdx];
        if (w >= 6) {
            hpStats.collect(delaySec);
        } else if (w >= 2) {
            mpStats.collect(delaySec);
        } else {
            lpStats.collect(delaySec);
        }
    }

    // 3. Emit OMNeT++ signal for @statistic[lifetime]
    emit(lifetimeSignal, lifetime);
    delete msg;
}

void Sink::finish()
{
    // Record system-wide scalars (in seconds)
    recordScalar("system_mean_delay", systemStats.getMean());
    recordScalar("system_min_delay", systemStats.getMin());
    recordScalar("system_max_delay", systemStats.getMax());
    recordScalar("system_packet_count", systemStats.getCount());

    // Record priority-class scalars
    recordScalar("HP_mean_delay", hpStats.getMean());
    recordScalar("HP_min_delay", hpStats.getMin());
    recordScalar("HP_max_delay", hpStats.getMax());
    recordScalar("HP_packet_count", hpStats.getCount());

    recordScalar("MP_mean_delay", mpStats.getMean());
    recordScalar("MP_min_delay", mpStats.getMin());
    recordScalar("MP_max_delay", mpStats.getMax());
    recordScalar("MP_packet_count", mpStats.getCount());

    recordScalar("LP_mean_delay", lpStats.getMean());
    recordScalar("LP_min_delay", lpStats.getMin());
    recordScalar("LP_max_delay", lpStats.getMax());
    recordScalar("LP_packet_count", lpStats.getCount());

    // Record per-user scalars
    for (int i = 0; i < nrUsers; i++) {
        std::string prefix = "user" + std::to_string(i) + "_";
        recordScalar((prefix + "mean_delay").c_str(), userStats[i].getMean());
        recordScalar((prefix + "min_delay").c_str(), userStats[i].getMin());
        recordScalar((prefix + "max_delay").c_str(), userStats[i].getMax());
        recordScalar((prefix + "packet_count").c_str(), userStats[i].getCount());
    }

    EV << "=== Sink Summary ===" << endl;
    EV << "System: count=" << systemStats.getCount()
       << ", mean=" << systemStats.getMean() * 1000.0 << " ms"
       << ", max=" << systemStats.getMax() * 1000.0 << " ms" << endl;
    EV << "HP (W>=6): mean=" << hpStats.getMean() * 1000.0 << " ms"
       << " | MP (W=2): mean=" << mpStats.getMean() * 1000.0 << " ms"
       << " | LP (W=1): mean=" << lpStats.getMean() * 1000.0 << " ms" << endl;
}
