//
// Created by Joseph Thompson on 2026-11-16.
//

#include "priority.h"

#include <cassert>
#include <functional>
#include <random>

#include "salbp_basics.h"
#include "SUALBSPSol.h"

//Assigns tasks to stations, respecting the cycle time. Does not perform any task ordering searches to improve
//the station ordering
SUALBSPSol station_oriented_assignment(const SUALBSP& albp,const std::vector<int>& ranking) {

    SUALBSPSol solution(albp.N) ;
    solution.ranking = ranking;
    std::vector<int> assigned(albp.N , 0);
    //Initialize
    solution.loads.assign(albp.N, 0);
    solution.task_assignment.assign(albp.N, 0);
    solution.task_order.assign(albp.N, 0);
    solution.station_assignments = {{}};
    for(int i = 0; i < albp.N; i++) {
        assigned[i] = albp.dir_pred[i].size();
    }
    int task_index = 0;
    int assigned_count = 0;
    int station = 0;
    int left_task = 0; //Saves some of the loop, only moves if the leftmost task of the vector is feasibly assigned
    int s_order = 0; //Current task position
    int first_task  = -1;// Tracking first task in station for back setup
    while (assigned_count < albp.N) {
        const int current_task = ranking[task_index];
        auto& tasks = solution.station_assignments[station];
        int previous_task = tasks[s_order];
        if (assigned[current_task] == 0 && solution.loads[station] + albp.setup_f(previous_task, current_task) +  albp.task_time[current_task] + albp.back_setup_f(current_task, first_task)  <= albp.C)  { //assign task to first available station
            solution.task_assignment[current_task] = station;
            solution.task_order[current_task] = s_order;
            solution.loads[station] += albp.task_time[current_task] + albp.setup_f(previous_task, current_task);
            if (s_order == 0) {
                first_task = current_task;
            }
            tasks.push_back(current_task);
            assigned[current_task] = -1;
            //Update left of array tracker, if applicable
            if (task_index == left_task) {
                left_task = task_index+1;

            }
            task_index = left_task;
            //Update availability of children
            for (const int j : albp.dir_suc[current_task]) {
                assigned[j] --;
                }
            s_order++;
            assigned_count++;
            continue;

            }
        //Move on to next station, start at beginning of list
        if (task_index >= albp.N-1) {
            if (tasks.size() >= 2) { //Nadd in back setup costs before closing station
                int first = tasks[0];
                int last        = tasks.back();
                solution.loads[station] += albp.back_setup_f(last, first);
            }
            //Tracks the highest loads (giving cycle time)
            if (solution.loads[station]> solution.cycle_time) {
                solution.cycle_time = solution.loads[station];
                solution.critical_stations = {station};
                assert(solution.cycle_time <=albp.C);
            }
            else if (solution.loads[station] == solution.cycle_time) {
                solution.critical_stations.push_back(station);
            }
            station += 1;
            s_order = 0;
            first_task = -1;
            solution.station_assignments.emplace_back();
            task_index = left_task;
        }
        else {
            task_index += 1;
        }

    }
    solution.n_stations = station + 1;
    solution.n_violations = count_violations(albp, solution.task_assignment);//real assignment violations
    //solution.n_ranking_violations = count_violations(albp, solution.task_ranking); //ranking violations

    if (solution.n_violations > 0) {
        throw std::runtime_error("Deep task assignment failed to create feasible solution");
    }
    return solution;
}




std::vector< SUALBSPSol> generate_priority_ranking_solutions(const SUALBSP &albp, const int n_random, std::optional<unsigned int> seed, std::optional<double> time_limit) {
    // Define ranking functions with their names
    double limit = time_limit.value_or(3600.0);

    auto priority_start = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration<double>(limit);
    std::vector<std::pair<std::string, std::function<std::vector<int>(const ALBP&)>>> ranking_functions = {
         {"task_number_ranking", task_number_ranking},
         {"inverse_task_number_ranking", inverse_task_number_ranking},
         {"ascending_task_time_ranking", ascending_task_time_ranking},
         {"descending_task_time_ranking", descending_task_time_ranking},
         {"n_parents_ranking", n_parents_ranking},
         {"n_children_ranking", n_children_ranking},
         {"n_suc_ranking", n_suc_ranking},
         {"pw_ranking", pw_ranking},
         {"cumulative_pw_ranking", cumulative_pw_ranking},
         {"average_pw_ranking", average_pw_ranking},
         {"as_up_ranking", as_up_ranking},
         {"as_lb_ranking", as_lb_ranking},
         {"as_up_avg_ranking", as_up_avg_ranking},
         {"t_over_as_up_ranking", t_over_as_up_ranking},
         {"slack_ranking", slack_ranking},
         {"suc_over_slack_ranking", suc_over_slack_ranking},
     };

    std::vector< SUALBSPSol> solutions;
    solutions.reserve(ranking_functions.size() + n_random);

    // Generate named rankings with solutions
    for (const auto& [name, func] : ranking_functions) {
        //check for time limit
        double elapsed_total = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - priority_start).count();
        if (elapsed_total >= limit) break;
        // Solve the problem and save the time
        auto start_time = std::chrono::steady_clock::now();
        std::vector<int> ranking = func(albp);
        SUALBSPSol solution = station_oriented_assignment(albp, ranking);
        auto end_time = std::chrono::steady_clock::now();

        solution.elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        solution.method = name;
        assert(solution.cycle_time <= albp.C);
        solutions.push_back( solution);

    }
    // Generate random rankings with solutions
    std::mt19937 rng(seed ? *seed : std::random_device{}());
    for (int i = 0; i < n_random; ++i) {
        //Check for time limit
        double elapsed_total = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - priority_start).count();
        if (elapsed_total >= limit) break;
        //Solve the problem and save the time
        auto start_time = std::chrono::steady_clock::now();
        std::string random_name = "random_ranking_" + std::to_string(i + 1);
        std::vector<int> ranking = random_ranking(albp, rng);
        SUALBSPSol solution = station_oriented_assignment(albp,  ranking);
        auto end_time = std::chrono::steady_clock::now();
        solution.elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        solution.method = random_name;
        assert(solution.cycle_time <= albp.C);
        solutions.push_back( solution);
    }
    return solutions;
}