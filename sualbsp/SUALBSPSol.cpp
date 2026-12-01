//
// Created by Joseph Thompson on 2026-11-16.
//

#include "SUALBSPSol.h"

#include <algorithm>
#include <cassert>



int calc_load(const std::vector<int>&s_assign, const SUALBSP &albp) {
    int total=0;
    for (int i=0; i<s_assign.size(); i++) {
        int ttime  =albp.task_time[s_assign[i]];
        int setup_time = 0;
        int back_setup_time= 0;
        if (i < s_assign.size()-1) {
            //Setuptime between tasks
            setup_time = albp.setup_f(s_assign[i], s_assign[i+1]);
        }
        else if (i == s_assign.size()-1) {
            //Recovery time to get back to start of station
            back_setup_time  = albp.back_setup_f(s_assign[i], s_assign[0]);
        }
        total+= ttime + setup_time + back_setup_time;
    }
    return total;
}

std::vector<std::vector<int>> build_station_assignments(
        const std::vector<int>& station,    // station[task]
        const std::vector<int>& position,   // position[task], order within its station
        int n_stations) {
    std::vector<std::vector<int>> result(n_stations);

    for (int task = 0; task < (int)station.size(); ++task) {
        if (station[task] >= 0)             // skip unassigned (-1)
            result[station[task]].push_back(task);
    }

    for (auto& tasks : result) {
        std::sort(tasks.begin(), tasks.end(),
                  [&](int a, int b) { return position[a] < position[b]; });
    }
    return result;
}

void SUALBSPSol::task_to_station_and_load(const SUALBSP &albp) {
        cycle_time= 0;
        station_assignments  = build_station_assignments(task_assignment, task_order, n_stations);
       station_to_load(albp);
    }


void SUALBSPSol::station_to_load(const SUALBSP &albp) {
    loads.clear();
    loads.resize(n_stations);
    for (int station = 0; station < station_assignments.size(); ++station) {
        loads[station] = calc_load(station_assignments[station], albp);
        if (loads[station] > cycle_time) {
            cycle_time = loads[station];
            critical_stations = {station};
            if (cycle_time > albp.C) {
                std::cout << cycle_time <<" OVERLOAD AT"<< station << std::endl;
            }
        }
        else if (loads[station] == cycle_time) {
            critical_stations.push_back(station);
        }
    }
}

void SUALBSPSol::station_to_task() {
    // Convert station assignment to task assignment
    task_assignment.clear();
    task_assignment.resize(n_tasks, -1);
    task_order.clear();
    task_order.resize(n_tasks, -1);

    for (int i = 0; i < station_assignments.size(); ++i) {
        for (int j = 0; j < station_assignments[i].size(); ++j) {
            int task = station_assignments[i][j];
            assert(task >= 0 && task < n_tasks);
            task_assignment[task] = i;
            task_order[task] = j;
        }
    }
}

// void SUALBSPSol::reverse(const SUALBSP &albp) {
//     //TODO:Fix load
//     std::reverse(station_assignments.begin(), station_assignments.end());
//     station_to_task();
//     if (!loads.empty()) {
//         std::reverse(loads.begin(), loads.end());
//         auto res   = get_critical_stations(loads);
//         cycle_time = res.first;
//         critical_stations = res.second;
//     }
// }
