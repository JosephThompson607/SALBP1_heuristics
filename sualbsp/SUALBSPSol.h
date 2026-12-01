//
// Created by Joseph Thompson on 2026-11-16.
//

#ifndef SUALBSP_SOLUTION_H
#define SUALBSP_SOLUTION_H

#include "sualbsp.h"
#include "../albp_solution.h"








class SUALBSPSol:public ALBPSolution {

    int n_tasks;
    public:

        std::vector<int> task_order; //Index within the station
        explicit SUALBSPSol(const int n_tasks) : ALBPSolution(n_tasks) {}
        void task_to_station_and_load(const SUALBSP &albp);
        void station_to_load(const SUALBSP &albp);
        void station_to_task();
        //void reverse(const SUALBSP &albp);

};




#endif //SUALBSP_SOLUTION_H
