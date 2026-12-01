//
// Created by Joseph Thompson on 2025-05-16.
//

#include "ils.h"

#include <vector>
#include <numeric>
#include <tuple>
#include <algorithm>
#include <iostream>
#include <random>
#include "../albp_solution.h"
#include "../ALBP.h"
#include "salbp_basics.h"
#include "lbs.h"
#include <optional>




void exchange_op(std::mt19937& gen, ALBPSolution &sol, const ALBP& _) {
    /*changes the ranking of an ALBPSolution by swapping two elements in list*/
    // Set up random number generation
    std::uniform_int_distribution<> dist(0, static_cast<int>(sol.ranking.size()) - 1);

    // Pick two distinct random indices
    const int index1 = dist(gen);
    int index2 = dist(gen);
    while (index1 == index2) {
        index2 = dist(gen);
    }



    // Swap the selected elements
    sol.task_ranking[sol.ranking[index1]] = index2;
    sol.task_ranking[sol.ranking[index2]] = index1;
    std::swap(sol.ranking[index1], sol.ranking[index2]);


}

std::tuple<int, int> get_task_bracket(const ALBPSolution &sol, const ALBP &albp, const int task_index) {
    int min_suc = albp.N;
    int max_pred= 0;


    for (const int pred : albp.dir_suc[task_index]) {
        if ( sol.task_ranking[pred] < min_suc) {
            min_suc = sol.task_ranking[pred];
        }
    }
    for (const int pred : albp.dir_pred[task_index]) {
        if ( sol.task_ranking[pred] > max_pred) {
            max_pred = sol.task_ranking[pred];
        }
    }

    return std::make_tuple(max_pred, min_suc);
}

void insertion(ALBPSolution &sol, const int from, const int to) {
    if (from == to) return;
    int lo, hi;

    if(from < to ) {
        std::rotate(sol.ranking.begin()+from, sol.ranking.begin()+from+1,sol.ranking.begin()+ to+1);
        lo = from;
        hi = to;
    } else if (from > to) {
        std::rotate(sol.ranking.begin()+ to, sol.ranking.begin()+from, sol.ranking.begin()+from+1);
        lo = to;
        hi = from;

    }
    for (int i = lo; i <= hi; ++i) {
        sol.task_ranking[sol.ranking[i]] = i;
    }
}
void float_shift_op(std::mt19937& gen, ALBPSolution &sol, const ALBP& albp) {
    /*changes the ranking of an ALBPSolution using float shift operator*/

    std::uniform_int_distribution<> dist(0, static_cast<int>(sol.ranking.size()) - 1);
    const int index1 = dist(gen);
    const int task = sol.ranking[index1];
    //Gets the latest predecessor and earliest successor
    auto [max_pred, min_suc] = get_task_bracket(sol, albp, task);
    //Note: allowing the float shift op to leave the thing in place if range is restricted
    std::uniform_int_distribution<> source_dist(max_pred, min_suc);
    const int to = std::min(static_cast<int>(sol.ranking.size()) - 1, source_dist(gen));
    insertion( sol,  index1, to);
}


void inversion_op(std::mt19937& gen, ALBPSolution &sol, const ALBP& albp) {
    std::uniform_int_distribution<> dist(0, albp.N - 1);

    // Pick two distinct random indices
    int from = dist(gen);
    int to = dist(gen);
    while (from == to) {
        to = dist(gen);
    }
    if (from > to) {
        int holder = from;
        from = to;
        to = holder;
    }
    std::reverse(sol.ranking.begin()+from, sol.ranking.begin()+to+1);
    for (int i = from; i <= to; ++i) {
        sol.task_ranking[sol.ranking[i]] = i;
    }

}



void insertion_op(std::mt19937& gen, ALBPSolution &sol, const ALBP& albp, const int range_start =0, int range_end = 0) {
    /*changes the ranking of an ALBPSolution by reinserting it into list*/
    if (range_end==0) {
        range_end = static_cast<int>(sol.ranking.size()) - 1;
    }
    std::uniform_int_distribution<> dist(range_start, range_end);

    // Pick two distinct random indices
    const int from = dist(gen);
    int to = dist(gen);
    while (from == to) {
        to = dist(gen);
    }
    insertion(sol, from, to);
}
bool time_exceeded(auto start, auto time_limit_s)  {
    auto now = std::chrono::steady_clock::now();

    return (now - start) >= time_limit_s;
}
void local_search(std::mt19937& gen, ALBPSolution& solution,const ALBP& albp,const float op_probs ,std::chrono::steady_clock::time_point start_time, std::chrono::duration<double> time_limit, const int n_tries=50) {
    //solution.station_to_ranking();

    std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
    int ni = 0;
    while (ni  <= n_tries && !time_exceeded(start_time, time_limit)) {
        ALBPSolution new_solution =solution;
        //new_solution.n_violations = count_violations(albp, new_solution.task_assignment);
        new_solution.n_ranking_violations = count_violations(albp,new_solution.task_ranking);
        if (new_solution.n_ranking_violations == 0) {
            float_shift_op(gen, new_solution, albp);
        }
        else {
            if (op_probs < distribution(gen)) {
                exchange_op(gen, new_solution, albp);

            }
            else {
                insertion_op(gen, new_solution, albp);
            }
        }
        shallow_task_assignment(albp, new_solution);

        if (new_solution.n_violations <= solution.n_violations && new_solution.n_stations < solution.n_stations|| (new_solution.n_stations <= solution.n_stations && new_solution.n_violations < solution.n_violations)) {
            task_oriented_assignment( albp, new_solution);
            solution = new_solution;
            solution.station_to_ranking(false);
            ni = 0;
        }
        else {
            ni ++;
        }
    }
}


ALBPSolution iterated_local_search(const ALBP &albp, const int max_iter, const float time_limit, float op_probs, const bool verbose,const std::vector<int> &initial_solution) {
    std::random_device rd;  // Uses hardware randomness if available
    std::mt19937 gen(rd());
    auto start = std::chrono::steady_clock::now();
    auto time_limit_s = std::chrono::duration<double>(time_limit);
    // Initialize an initial (potentially infeasible) solution
    ALBPSolution best_solution = generate_approx_solution(albp, 800, initial_solution);
    //prints the best solution
    ALBPSolution candidate = best_solution;
    //Improves the solution with local search
    int iter = 0;
    const int lb = calc_salbp_1_bin_lbs(albp.task_time, albp.C);
    if (verbose) std::cout << "Performing local search. first iter " << std::endl;
    local_search(gen, candidate, albp, op_probs, start, time_limit_s);
    // std::cout << "assigning tasks deep" << std::endl;
    //task_oriented_assignment(albp, candidate);

    while (iter < max_iter && !time_exceeded(start, time_limit_s) && !(candidate.n_stations == lb && candidate.n_violations == 0)) {
        if (verbose) {
            std::cout << "Performing local search. Iteration no: " << iter <<" n_violations: "<< candidate.n_violations << " n_stations " << candidate.n_stations << std::endl;
        }
        // Perform local search
        // candidate.station_to_ranking();
        inversion_op(gen, candidate, albp);
        shallow_task_assignment(albp, candidate);
        local_search(gen, candidate, albp, op_probs, start, time_limit_s);
        if ((candidate.n_stations < best_solution.n_stations && candidate.n_violations  <= best_solution.n_violations) || (candidate.n_stations <= best_solution.n_stations && candidate.n_violations < best_solution.n_violations)) {
        //if (candidate.n_stations < best_solution.n_stations && candidate.n_violations == 0){
            if (verbose) std::cout << "found good solution . Iteration no: " << iter << " n_violations: " <<  candidate.n_violations <<" n_stations: " << candidate.n_stations << std::endl;

            best_solution = candidate;
            if (candidate.n_stations == lb && candidate.n_violations == 0) {
               if (verbose) std::cout << "Found optimal solution, proven by lb. terminating search at: " << iter << std::endl;
                break;
            }
        }
        iter++;
    }
    if (best_solution.n_violations > 0) {
        task_oriented_assignment(albp, best_solution );
        if (verbose) std::cout <<std::endl << "fixing broken solution" <<std::endl;

    }
    // Return the best solution found
    best_solution.station_to_load(albp);
    best_solution.method = "ILS";
    return best_solution;
}


ALBPSolution ils_solve_SALBP1(const int C,const int N, const std::vector<int> &task_times, const std::vector<std::vector<int> > &raw_precedence, const int max_iter, const std::optional<float> time_limit, const float op_probs,const bool verbose,  const std::vector<int> &initial_solution) {
    ALBP albp = ALBP::type_1(C, N, task_times, raw_precedence);
    float time_l = time_limit.value_or(7200.);
    ALBPSolution result =iterated_local_search(albp, max_iter, time_l, op_probs, verbose, initial_solution);
    return result;
}
