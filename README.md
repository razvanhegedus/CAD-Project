# LTE MAC Downlink PRB Scheduler (OMNeT++ 6.4.0)

Discrete-event simulation of an LTE MAC downlink Physical Resource Block (PRB) scheduler implemented in **OMNeT++ 6.4.0** (C++ / NED) with Python post-processing and visualization.

## System Model
- **Topology:** `K = 10` User Equipments (`user[0..9]`), `B = 30` PRBs, `1 ms` Transmission Time Interval (TTI).
- **Traffic & Queuing:** Fixed-size packets (`1 packet = 1 PRB`), Poisson arrivals across network loads $\rho \in \{0.30, 0.50, 0.70, 0.90\}$, FIFO per-user MAC queues (`MyQ`).
- **Priority Classes:**
  - **High Priority (HP, $W=6$):** `user[0..1]`
  - **Medium Priority (MP, $W=2$):** `user[2..6]`
  - **Low Priority (LP, $W=1$):** `user[7..9]`

## Implemented Scheduling Algorithms (`Scheduler.cc`)
1. **`FIXED`:** Non-work-conserving static split ($B / K = 3$ PRBs/user regardless of queue occupancy).
2. **`RR` (Round Robin):** Work-conserving per-PRB auction maximizing waiting time $t_{\text{now}} - t_{\text{last\_served}}[i]$.
3. **`WRR` (Weighted Round Robin):** Per-PRB auction weighted by priority class $(t_{\text{now}} - t_{\text{last\_served}}[i]) \cdot W[i]$.
4. **`LQ` (Longest Queue):** Per-PRB auction prioritizing weighted backlog $q[i] \cdot W[i]$.
5. **`OS` (Opportunistic Scheduling):** Per-PRB auction maximizing instantaneous radio link quality $r[i]$.
6. **`PF` (Proportional Fair):** Per-PRB auction balancing waiting time, priority weight, and channel quality $(t_{\text{now}} - t_{\text{last\_served}}[i]) \cdot W[i] \cdot r[i]$.

## Build & Run
```bash
# Compile release binary
opp_makemake -f --deep
make MODE=release all

# Run full parameter sweep (6 algorithms x 4 loads x 3 seeds = 72 runs)
./out/clang-release/MacScheduler -u Cmdenv -c CompareAll

# Generate summary CSV and comparison plots
python plot_results.py