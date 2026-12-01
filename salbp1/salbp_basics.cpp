//
// Created by Joseph Thompson on 2025-09-11.
//
#include "../albp_solution.h"
#include "../ALBP.h"
#include "Hoff.h"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <functional>
#include <stdexcept>  // For std::runtime_error
#include "salbp_basics.h"
#include "lbs.h"
#include <cassert>
#include <optional>
#include <map>
#include <chrono>
#include <unordered_set>





std::vector<int> calc_earliest_station_dir(const ALBP& albp) {
    std::vector<int> earliest_station(albp.N, 0);
    for (int i=0; i < albp.task_time.size(); i++) {
        earliest_station[i] = albp.task_time[i];
        for (int j: albp.dir_pred[i]) {
            earliest_station[i] += albp.task_time[j];
        }
        earliest_station[i] = (earliest_station[i] + albp.C -1) / albp.C;
    }
    return earliest_station;
}





void task_oriented_assignment(const ALBP& albp,ALBPSolution& solution) {
    std::vector<int> task_assignment(albp.N, -1);
    std::vector<int> ranking = solution.ranking;
    //std::vector<int> station_time(albp.N, 0);//Using N upper bound for station times
    std::vector station_cap(albp.N, albp.C);
    int task_index = 0;
    int n_stations = 0;
    while (!ranking.empty()) {
        const int current_task = ranking[task_index];
        bool can_assign = true;
        int left_station = 0;
        for (const int pred : albp.dir_pred[current_task]) {//Check if predecessors are all assigned
            if (task_assignment[pred] == -1) {
                can_assign = false;
                break;
            }
            if (task_assignment[pred] > left_station) {
                left_station = task_assignment[pred];
            }
        }
        if (can_assign) { //assign task to first available station
            for (int i = left_station; i < albp.N; ++i) {
                if (station_cap[i] - albp.task_time[current_task] >=0) {
                    task_assignment[current_task] = i;
                    station_cap[i] -= albp.task_time[current_task];
                    ranking.erase(ranking.begin()+task_index); //Potentially slow, will see
                    if (i + 1> n_stations) {
                        n_stations = i+1;
                    }
                    break;
                }
            }
        task_index = 0; //go back to check first task
        }
        else {
            task_index += 1;
        }

    }
    solution.n_stations = n_stations;
    solution.task_assignment = task_assignment;
    solution.task_to_station();
    solution.n_violations = count_violations(albp, solution.task_assignment);//real assignment violations
    solution.n_ranking_violations = count_violations(albp, solution.task_ranking); //ranking violations


    if (solution.n_violations > 0) {
        throw std::runtime_error("Deep task assignment failed to create feasible solution");
    }


}


bool check_assignability(const ALBP& albp,const std::vector<int>& task_assignment, const int current_task) {
     bool can_assign = true;

     for (const int pred : albp.dir_pred[current_task]) {//Check if predecessors are all assigned
         if (task_assignment[pred] == -1) {
             can_assign = false;
             break;
         }

     }
     return can_assign;

 }

std::vector<int> sum_columns(const std::vector<int>& matrix,const int n) {
    std::vector<int> column_sums(n, 0);

    for (int col = 0; col < n; ++col) {
        for (int row = 0; row < n; ++row) {
            int index = row * n + col;
            column_sums[col] += matrix[index];
        }
    }

    return column_sums;
}

//Station assignment that ignores precedence relations (Used for a mh)
ALBPSolution careless_station_oriented_assignment(const ALBP& albp, std::default_random_engine& rng) {
    ALBPSolution solution(albp.N);


    std::vector<int> assigned(albp.N, 0);
    solution.loads.assign(albp.N, 0);
    solution.station_assignments = {{}};

    // Initialize predecessor counts
    std::vector<int> ready_tasks;
    ready_tasks.reserve(albp.N);
    for(int i = 0; i < albp.N; i++) {
        assigned[i] = albp.dir_pred[i].size();
        if (assigned[i] == 0) {
            ready_tasks.push_back(i);
        }
    }


    int assigned_count = 0;
    int station = 0;
    int ready_idx = 0;  // Index into ready_tasks
    std::vector<int> next_station_tasks;
    next_station_tasks.reserve(albp.N);
    while (assigned_count < albp.N) {

        // Try to assign all ready tasks to current station
        while (!ready_tasks.empty()) {
            std::uniform_int_distribution<size_t> dist(0, ready_tasks.size() - 1);
            size_t idx = dist(rng);
            int current_task = ready_tasks[idx];
            ready_tasks[idx] = ready_tasks.back();
            ready_tasks.pop_back();


            if (solution.loads[station] + albp.task_time[current_task] <= albp.C) {
                // Assign task
                solution.task_assignment[current_task] = station;
                solution.loads[station] += albp.task_time[current_task];
                solution.station_assignments[station].push_back(current_task);
                assigned[current_task] = -1;
                assigned_count++;

                // Update successors and add newly ready tasks
                for (const int j : albp.dir_suc[current_task]) {
                    assigned[j]--;
                    if (assigned[j] == 0) {
                        ready_tasks.push_back(j);
                    }
                }

                ready_idx++;
            } else {
                next_station_tasks.push_back(current_task);
                // Can't fit this task, try next one
                ready_idx++;
            }
        }
        station++;
        ready_tasks = next_station_tasks;
        next_station_tasks.clear();
        next_station_tasks.reserve(albp.N);
        solution.station_assignments.emplace_back();
        ready_idx = 0;  // Reset to try all ready tasks on new station
    }
    solution.station_assignments.pop_back(); //There is an extra empty station
    solution.n_stations = station;
    solution.n_violations = count_violations(albp, solution.task_assignment);
    // Skip ranking violation check since we don't care
    solution.n_ranking_violations = 0;

    if (solution.n_violations > 0) {
        throw std::runtime_error("Careless station assignment failed to create feasible solution");
    }

    return solution;
}



ALBPSolution station_oriented_assignment(const ALBP& albp,const std::vector<int>& ranking) {

    ALBPSolution solution(albp.N) ;
    std::vector<int> order(albp.N);
    for (int t = 0; t < albp.N; ++t) order[ranking[t]] = t;   // position -> task
    solution.ranking = order;
    std::vector<int> assigned(albp.N , 0);
    //Initi
    solution.loads.assign(albp.N, 0);
    solution.station_assignments = {{}};
    for(int i = 0; i < albp.N; i++) {
        assigned[i] = albp.dir_pred[i].size();

    }
    int task_index = 0;
    int assigned_count = 0;
    int station = 0;
    int left_task = 0; //Saves some of the loop, only moves if the leftmost task of the vector is feasibly assigned

    while (assigned_count < albp.N) {
        const int current_task = solution.ranking[task_index];
        if (assigned[current_task] == 0 && solution.loads[station] + albp.task_time[current_task] <= albp.C)  { //assign task to first available station
            solution.task_assignment[current_task] = station;
            solution.loads[station] += albp.task_time[current_task];
            solution.station_assignments[station].push_back(current_task);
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

            assigned_count++;
            continue;

            }
        //Move on to next station, start at beginning of list
        if (task_index >= albp.N-1) {
            station += 1;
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

ALBPSolution ranking_to_solution(const int C, const int N, const std::vector<int>& task_times, const std::vector<std::vector<int>>& raw_precedence, const std::vector<int>& ranking) {
    ALBP albp = ALBP::type_1(C, N, task_times, raw_precedence, false, true);
    ALBPSolution solution = station_oriented_assignment(albp, ranking);
    solution.task_assignment_to_ranking(); //Gets the reconstructed ranking after station assignment
    return solution;
}




ALBPSolution filler_heuristic(const ALBP& albp,const std::vector<int>& original_ranking, bool move_target) {
    ALBPSolution solution(albp.N) ;
    solution.ranking = original_ranking;
    std::vector<int> ranking = original_ranking;
    //std::vector<int> station_time(albp.N, 0);//Using N upper bound for station times
    solution.loads.resize(albp.S, 0);
    int task_times = std::accumulate(albp.task_time.begin(), albp.task_time.end(), 0);
    int target = (task_times + albp.S -1)/ ( albp.S);

    int max_time = 0;
    int task_index = 0;
    int station = 0;
    while (!ranking.empty()) {
        //std::cout << "station "<< station << "total task Time" << task_times <<" The target " << target << std::endl;
        const int current_task = ranking[task_index];
        if (check_assignability(albp, solution.task_assignment, current_task) && solution.loads[station] <= target)  { //assign task to first available station
            solution.task_assignment[current_task] = station;
            solution.loads[station] += albp.task_time[current_task];
            ranking.erase(ranking.begin()+task_index); //Potentially slow, will see
            if (solution.loads[station] > max_time) {
                max_time = solution.loads[station];
            }
            task_index = 0;
            continue;
        }

        if (task_index >= ranking.size()-1) {
            task_times -= solution.loads[station];
            task_index = 0;
            station += 1;
            if (station < albp.S) {
                if (move_target){//New target depends on the remaining tasks and stations (w/ceiling trick)
                    target = (task_times + albp.S-1 -station )/ ( albp.S -station);
                }

            }
            else {
                throw std::runtime_error("ran out of stations for filler heuristic");
            }



        }
        else {
            task_index += 1;
        }

    }
    solution.n_stations = station + 1;
    solution.cycle_time = max_time;
    solution.task_to_station();
    solution.n_violations = count_violations(albp, solution.task_assignment);//real assignment violations
    solution.n_ranking_violations = count_violations(albp, solution.task_ranking); //ranking violations


    if (solution.n_violations > 0 || solution.n_stations > albp.S) {
        throw std::runtime_error("filler heuristic failed to create feasible solution");
    }
    return solution;

}


std::vector<int> random_ranking(const ALBP&albp, std::mt19937& rng) {

    std::vector<int> ranking(albp.N);
    // Fill with 0 to N-1
    std::iota( ranking.begin(), ranking.end(), 0 );

    // Shuffle

    std::shuffle(ranking.begin(), ranking.end(), rng);
    return ranking;
}
std::vector<int> ascending_task_time_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    // Sort indices based on the values in taskTimes
    std::sort(indices.begin(), indices.end(), [&](int i, int j) {
        return albp.task_time[i] < albp.task_time[j];
    });

    // Assign ranks

    for (int rank = 0; rank < albp.N; ++rank) {
        ranking[indices[rank]] = rank;
    }

    return ranking;
}
std::vector<int> descending_task_time_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    // Sort indices based on the values in taskTimes
    std::sort(indices.begin(), indices.end(), [&](int i, int j) {
        return albp.task_time[i] > albp.task_time[j];
    });

    // Assign ranks

    for (int rank = 0; rank < albp.N; ++rank) {
        ranking[indices[rank]] = rank;
    }

    return ranking;
}


std::vector<int> inverse_task_number_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    // Fill with 0 to N-1
    std::iota( ranking.begin(), ranking.end(), 0 );
    std::reverse(ranking.begin(), ranking.end());
    return ranking;
}
std::vector<int> task_number_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    // Fill with 0 to N-1
    std::iota( ranking.begin(), ranking.end(), 0 );
    return ranking;
}


std::vector<int> n_suc_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    // Sort indices based on the values in taskTimes
    std::sort(indices.begin(), indices.end(), [&](int i, int j) {
        return albp.suc[i].size() > albp.suc[j].size();
    });
    for (int rank = 0; rank < albp.N; ++rank) {
        ranking[indices[rank]] = rank;
    }

    return ranking;
}

std::vector<int> n_parents_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    // Sort indices based on the values in taskTimes
    std::sort(indices.begin(), indices.end(), [&](int i, int j) {
        return albp.dir_pred[i].size() > albp.dir_pred[j].size();
    });
    for (int rank = 0; rank < albp.N; ++rank) {
        ranking[indices[rank]] = rank;
    }

    return ranking;
}

std::vector<int> n_children_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    // Sort indices based on the values in taskTimes
    std::sort(indices.begin(), indices.end(), [&](int i, int j) {
        return albp.dir_suc[i].size() > albp.dir_suc[j].size();
    });
    for (int rank = 0; rank < albp.N; ++rank) {
        ranking[indices[rank]] = rank;
    }

    return ranking;
}

void calc_pw(const ALBP &albp, std::vector<int>& weights, int i) {
    weights[i] = albp.task_time[i]; // Own weight
    //Iterates through the transitive closure matrix and adds to weights
    for (const auto &suc : albp.suc[i]) {
        weights[i] += albp.task_time[suc];
    }
}

std::vector<int>  get_positional_weight(const ALBP &albp) {
    std::vector<int> weights(albp.N);
    for (int i = 0; i < albp.N; ++i) {
        calc_pw(albp, weights, i);
    }
    return weights;
}

void calc_rpw(const ALBP &albp, std::vector<int>& weights, int i) {
    weights[i] = albp.task_time[i]; // Own weight
    //Iterates through the transitive closure matrix and adds to weights
    for (const auto &pred : albp.pred[i]) {
        weights[i] += albp.task_time[pred];
    }
}

std::vector<int>  get_reverse_positional_weight(const ALBP &albp) {
    std::vector<int> weights(albp.N);
    for (int i = 0; i < albp.N; ++i) {
        calc_rpw(albp, weights, i);
    }
    return weights;
}


std::vector<int>  get_alloc_station_ub(const ALBP &albp) {
    std::vector<int> weights(albp.N);
    for (int i = 0; i < albp.N; ++i) {
        int pw = albp.task_time[i]; // Own weight
        //Iterates through the transitive closure matrix and adds to weights
        for (const auto &suc : albp.suc[i]) {
            pw += albp.task_time[suc];
        }
        weights[i]  = albp.N + 1 - (albp.C + pw-1)/ albp.C; //using integer trick for rounding
    }
    return weights;
}

std::vector<int>  get_alloc_station_lb(const ALBP &albp) {
    std::vector<int> weights(albp.N);
    for (int i = 0; i < albp.N; ++i) {
        int pw = albp.task_time[i]; // Own weight
        //Iterates through the transitive closure matrix and adds to weights
        for (const auto &suc : albp.pred[i]) {
            pw += albp.task_time[suc];
        }
        weights[i]  = (albp.C + pw -1)/ albp.C; //using integer trick for rounding
    }
    return weights;
}


std::vector<int>  pw_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);

    //Gets the positional weight for each task
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    std::vector<int> weights = get_positional_weight(albp);

    //sorts

    // Sort indices based on corresponding weights
    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
        return weights[a] > weights[b];  //descending order
    });
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}


std::vector<int> sternatz_ranking(const ALBP&albp, bool reverse) {
    /* Ranking scheme from "Enhanced multi-Hoffmann heuristic for efficiently solving
     * real-world assembly line balancing problems in automotive industry"
     * Sternatz weighting is the task time div c + n_pred(suc) / max(pred(suc)) + heads+t_time div c + tails/max(that)
     * reverse is 0 for forward and 1 for backward
     */

    std::vector<int> indices(albp.N);
    std::vector<int> ranking(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    std::vector<float> weights;
    weights.reserve(albp.task_time.size());
    std::vector<float> head_tails_ratios;
    head_tails_ratios.reserve(albp.task_time.size());
    std::vector<float> heads = get_heads(albp, false);
    std::vector<float> tails = get_tails(albp, false);
    std::vector<int> degree(albp.N);
    float max_heads_tails = 1.0;
    int max_degree = 1;
    for (int i = 0; i < albp.N; ++i) {
        int task_time = albp.task_time[i];
        float ratio = static_cast<float>(task_time) / albp.C;
        weights.push_back(ratio);
        float heads_tails = ratio + heads[i] + tails[i];
        max_heads_tails = std::max(max_heads_tails, heads_tails);
        head_tails_ratios.push_back(heads_tails);
        if (reverse) degree[i] = albp.pred[i].size();
        else degree[i] = albp.suc[i].size();
        max_degree = std::max(max_degree, degree[i]);
    }
    for (int i = 0; i < albp.N; ++i) {
        weights[i] = weights[i] + head_tails_ratios[i]/ max_heads_tails + static_cast<float>(degree[i]) / max_degree;
    }
        std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
        return weights[a] > weights[b];  // Ascending order
    });
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}

std::vector<int>  rpw_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);

    //Gets the positional weight for each task
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    std::vector<int> weights = get_reverse_positional_weight(albp);

    //sorts

    // Sort indices based on corresponding weights
    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
        return weights[a] > weights[b];  // Ascending order
    });
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}


std::vector<int> cumulative_pw_ranking(const ALBP&albp){
    //Gets the positional weight for each task
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    const std::vector<int> pw = get_positional_weight(albp);
    std::vector<int> cum_pw = albp.task_time;
    for (int task = 0; task < albp.N; ++task) {
        for (int const suc: albp.suc[task]) {
            cum_pw[task] += pw[suc];
        }
    }
    // Sort indices based on corresponding weights
    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
        return cum_pw[a] > cum_pw[b];  // Ascending order
    });
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}

std::vector<int> average_pw_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    std::vector<int> weights = get_positional_weight(albp);
    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
    return weights[a]/ static_cast <double>(albp.suc[a].size()) > weights[b]/static_cast <double>(albp.suc[b].size());  // Ascending order
    });
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}

std::vector<int> as_up_avg_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    std::vector<int> weights = get_alloc_station_ub(albp);
    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
    return weights[a]/static_cast <double>( albp.suc[a].size() )< weights[b] /static_cast <double>(albp.suc[b].size());  // Ascending order
});
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;

}
std::vector<int> as_up_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    std::vector<int> weights = get_alloc_station_ub(albp);
    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
    return weights[a] < weights[b];  // Ascending order
});
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}

std::vector<int> t_over_as_up_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    std::vector<int> weights = get_alloc_station_ub(albp);
    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
    return static_cast<double>(albp.task_time[a]) / weights[a] < static_cast<double>(albp.task_time[b]) / weights[b];
});
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}
std::vector<int> as_lb_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    std::vector<int> weights = get_alloc_station_lb(albp);


    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
return  weights[a]  < weights[b];
    });
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}

std::vector<int> slack_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    static std::vector<int> lb = get_alloc_station_lb(albp);
    static std::vector<int> ub = get_alloc_station_ub(albp);


    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
return  ub[a]-lb[a]  < ub[b]-lb[b];
    });
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}

std::vector<int> suc_over_slack_ranking(const ALBP&albp) {
    std::vector<int> ranking(albp.N);
    std::vector<int> indices(albp.N);
    std::iota( indices.begin(), indices.end(), 0 );
    static std::vector<int> lb = get_alloc_station_lb(albp);
    static std::vector<int> ub = get_alloc_station_ub(albp);


    std::sort(indices.begin(),indices.end(), [&](const int a, const int b) {
return   static_cast<double>(albp.suc[a].size())/ (ub[a]-lb[a])  < static_cast<double>(albp.suc[b].size())/ (ub[b]-lb[b]);
    });
    for (int rank = 0; rank < indices.size(); ++rank) {
        ranking[indices[rank]] = rank;
    }
    return ranking;
}


int count_violations(const ALBP&albp, const std::vector<int>& task_assignment) {
    int violations = 0;
    for (const auto& rel : albp.precedence_relations) {
        int parent = rel.parent;
        int child = rel.child;
        if (task_assignment[parent] > task_assignment[child]) {
            violations++;
        }
    }
    return violations;
}


void shallow_insert(const ALBP& albp, ALBPSolution& solution, const int task, int& max_station ) {
    for (int j = 0; j < solution.loads.size(); ++j) { //using upper bound of N stations
        if (solution.loads[j] + albp.task_time[task] <=albp.C) {
            solution.task_assignment[task] = j;
            solution.station_assignments[j].push_back(task);
            solution.loads[j] += albp.task_time[task];

            return;
        }

    }
    //No available station, assign to next station

    solution.task_assignment[task] = max_station;
    solution.station_assignments[max_station] = {task};
    solution.loads.push_back(albp.task_time[task]);
    max_station++;
}

void shallow_task_assignment( const ALBP&albp,  ALBPSolution& solution) {
    // Assign tasks to stations based on the ranking
    solution.n_stations = 0;
    solution.task_assignment.resize(albp.N, -1);
    solution.station_assignments.clear();
    solution.station_assignments.resize(albp.N); //using upper bound of N stations
    //creates a vector of size N with Cycle time
    solution.loads.clear();
    solution.loads.reserve(albp.N);
    int max_station = 0;
    for (int i = 0; i < albp.N; ++i) {
        int task = solution.ranking[i];
        // Find the first station that can accommodate the task
        shallow_insert( albp, solution, task,  max_station );
        }
    solution.n_stations = max_station + 1;
    //calculates the number of violations
    solution.n_violations = count_violations(albp, solution.task_assignment);
    solution.n_ranking_violations = count_violations(albp, solution.task_ranking);


}


std::vector<std::vector<int> > generate_rankings(const ALBP &albp, const int n_random, std::optional<unsigned int> seed) {

    //Generating task number ranking
    std::vector<std::function<std::vector<int>(const ALBP&)>> ranking_functions = {
         task_number_ranking,
         inverse_task_number_ranking,
         ascending_task_time_ranking,
         descending_task_time_ranking,
         n_parents_ranking,
         n_children_ranking,
        n_suc_ranking,
        pw_ranking,
        cumulative_pw_ranking,
        average_pw_ranking,
        as_up_ranking,
        as_lb_ranking,
        as_up_avg_ranking,
        t_over_as_up_ranking,
        slack_ranking,
        suc_over_slack_ranking,
    };
    std::vector<std::vector<int>> rankings;
    rankings.reserve(ranking_functions.size()+n_random);
    for (const auto& func : ranking_functions) {
        rankings.push_back(func(albp));
    }

    // // Generate more rankings
    std::mt19937 rng(seed ? *seed : std::random_device{}());


    for (int i = 0; i < n_random; ++i) {
        std::vector<int> ranking = random_ranking( albp, rng);
        rankings.push_back(ranking);
    }

    return rankings;
}
void sort_by_ranking(std::vector<int>& items, const std::vector<int>& ranking) {
    std::sort(items.begin(), items.end(),
        [&ranking](int a, int b) {
            return ranking[a] < ranking[b];
        });
}

std::vector<ALBPSolution> generate_solutions( const ALBP &albp, const int n_random, std::optional<unsigned int> seed = std::nullopt) {
    // First generates a list of rankings for the tasks. It will be a vector of vectors, one for each ranking of size N
    // Then generates a solution for each ranking
    std::vector<ALBPSolution> solutions;
    std::cout << "generating initial solutions" << std::endl;

    for (const std::vector<std::vector<int>> rankings = generate_rankings(albp, n_random, seed); const auto & task_ranking : rankings) {
        ALBPSolution solution(albp.N);
        solution.task_ranking = task_ranking;
        solution.task_ranking_to_ranking();
        shallow_task_assignment(albp, solution);
        solutions.push_back(solution);
    }
    //Add in hoffman solution
    //solutions.push_back( hoff_solve_salbp1(albp));
    return solutions;
}

ALBPSolution process_init_solution( const ALBP &albp, const std::vector<int> &initial_solution) {
    /* Reads in an initial task assignment. Assumes indexing starts at zero and initial solution is feasible*/
    ALBPSolution solution(albp.N);
    solution.n_stations = *std::max_element(initial_solution.begin(), initial_solution.end()) + 1;
    solution.task_assignment = initial_solution;
    solution.task_to_station();
    solution.station_to_ranking(false);
    solution.ranking_to_task_ranking();
    solution.station_to_load(albp);
    solution.find_windows(albp);
    solution.n_violations=count_violations(albp, solution.task_assignment);
    if (solution.cycle_time > albp.C) {
        std::cout << "SALBP-1 warning: It seems like the max load is greater than the problem cycle time " << std::endl;
    }
    if (solution.n_violations >0) {
        throw std::invalid_argument( "Input solution has precedence constraint violations" );

    }

    return solution;
}

ALBPSolution generate_approx_solution(const ALBP&albp, const int n_random, const std::vector<int> &initial_solution)
{
     std::vector<ALBPSolution>  candidates = generate_solutions(albp, n_random);
    //Add in optional initial solution to the pool of candidates
    if (!initial_solution.empty()) {
        candidates.push_back( process_init_solution(albp, initial_solution) );
    }


    // Select the best solution from the generated solutions
    std::cout <<"finding best initial solution" << std::endl;
    ALBPSolution best_solution = candidates[0];
    int n_stations = best_solution.n_stations;
    int n_violations = best_solution.n_violations;
    for (const auto& sol : candidates) {
        if (sol.n_stations < n_stations) { // selects solution with the least number of stations
            n_stations = sol.n_stations;
            n_violations = sol.n_violations;
            best_solution = sol;
        }
        else if (sol.n_stations == n_stations) { //tiebreaker-- smaller number of violations
            if (sol.n_violations < n_violations) {
                n_violations = sol.n_violations;
                best_solution = sol;
            }
        }
    }
    if (candidates.empty()) {
        throw std::runtime_error("No solutions generated");
    }
    best_solution.cycle_time = albp.C;
    return best_solution;
}

inline double ms_since(const std::chrono::steady_clock::time_point& start) {
    return std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start
    ).count();
}


std::vector< ALBPSolution> generate_priority_ranking_solutions(const ALBP &albp, const int n_random, std::optional<unsigned int> seed, std::optional<double> time_limit) {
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

    std::vector< ALBPSolution> solutions;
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
        ALBPSolution solution = station_oriented_assignment(albp, ranking);
        auto end_time = std::chrono::steady_clock::now();

        solution.elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        solution.method = name;
        solution.station_to_load(albp);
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
        ALBPSolution solution = station_oriented_assignment(albp,  ranking);
        auto end_time = std::chrono::steady_clock::now();
        solution.elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        solution.method = random_name;
        solution.station_to_load(albp);
        solutions.push_back( solution);
    }
    return solutions;
}

std::vector< ALBPSolution> priority_salbp_2(const ALBP &albp, const int n_random, bool move_target, std::optional<unsigned int> seed) {

    // Define ranking functions with their names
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

    std::vector< ALBPSolution> solutions;
    solutions.reserve(ranking_functions.size() + n_random);

    // Generate named rankings with solutions
    for (const auto& [name, func] : ranking_functions) {
        // Start the timer
        auto start_time = std::chrono::steady_clock::now();
        std::vector<int> ranking = func(albp);
        ALBPSolution solution = filler_heuristic(albp, ranking, move_target);
        auto end_time = std::chrono::steady_clock::now();
        solution.elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        solution.method = name;
        solutions.push_back( solution);
    }
    std::mt19937 rng(seed ? *seed : std::random_device{}());

    // Generate random rankings with solutions
    for (int i = 0; i < n_random; ++i) {
        auto start_time = std::chrono::steady_clock::now();
        std::string random_name = "random_ranking_" + std::to_string(i + 1);
        std::vector<int> ranking = random_ranking(albp, rng);
        ALBPSolution solution = filler_heuristic(albp, ranking, move_target);
        auto end_time = std::chrono::steady_clock::now();
        solution.elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        solution.method = random_name;
        solutions.push_back( solution);
    }

    return solutions;
}

std::vector<ALBPSolution>  priority_solve_salbp_2(const int S,const int N, const std::vector<int>& task_times, const std::vector<std::vector<int>>& raw_precedence, const int n_random, const bool move_target, std::optional<unsigned int> seed) {
    ALBP albp = ALBP::type_2(S, N, task_times, raw_precedence);

    std::vector<ALBPSolution> generated_solutions = priority_salbp_2(albp, n_random, move_target, seed);
    return generated_solutions;
}

ALBPSolution priority_solve_salbp_1(const ALBP &albp, int n_random, std::optional<unsigned int> seed, std::optional<double> time_limit) {


    std::vector<ALBPSolution> generated_solutions = generate_priority_ranking_solutions(albp, n_random, seed, time_limit);
    ALBPSolution best_solution = generated_solutions[0];
    for (int j =1; j < generated_solutions.size(); ++j) {
        if (generated_solutions[j].n_stations < best_solution.n_stations) {
            best_solution = generated_solutions[j];
        }
    }
    best_solution.find_windows(albp);
    return best_solution;
}


std::vector<ALBPSolution>  priority_solve_salbp_1(const int C,const int N, const std::vector<int>& task_times, const std::vector<std::vector<int>>& raw_precedence, const int n_random, std::optional<unsigned int> seed, std::optional<double> time_limit) {
     ALBP albp = ALBP::type_1(C, N, task_times, raw_precedence);

     std::vector<ALBPSolution> generated_solutions = generate_priority_ranking_solutions(albp, n_random, seed, time_limit);
     return generated_solutions;
 }
