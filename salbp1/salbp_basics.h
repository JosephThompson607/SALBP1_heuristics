//
// Created by Joseph Thompson on 2025-09-11.
//

#ifndef SALBP_BASICS_H
#define SALBP_BASICS_H
#include <optional>
#include "../ALBP.h"
#include "../albp_solution.h"
#include "random"

std::vector<int>  get_positional_weight(const ALBP &albp);
std::vector<int>  get_reverse_positional_weight(const ALBP &albp);
ALBPSolution generate_approx_solution( const ALBP&albp,  int n_random,  const std::vector<int> &initial_solution = std::vector<int>());
ALBPSolution process_init_solution( const ALBP &albp, const std::vector<int> &initial_solution);
std::vector<ALBPSolution> generate_priority_ranking_solutions(const ALBP&albp, int n_random, std::optional<unsigned int> seed =  std::nullopt, std::optional<double> time_limit=  std::nullopt);
std::vector<int> pw_ranking(const ALBP &albp);
std::vector<int> rpw_ranking(const ALBP &albp);
std::vector<int> task_number_ranking(const ALBP&albp);
std::vector<int> inverse_task_number_ranking(const ALBP&albp);
std::vector<int> suc_over_slack_ranking(const ALBP&albp);
std::vector<int> descending_task_time_ranking(const ALBP&albp);
std::vector<int> ascending_task_time_ranking(const ALBP&albp);
std::vector<int> random_ranking(const ALBP&albp, std::mt19937& rng);
std::vector<int> n_parents_ranking(const ALBP&albp);
std::vector<int> n_children_ranking(const ALBP&albp);
std::vector<int> as_up_avg_ranking(const ALBP&albp);
std::vector<int> as_up_ranking(const ALBP&albp);
std::vector<int> cumulative_pw_ranking(const ALBP&albp);
std::vector<int> sternatz_ranking(const ALBP&albp, bool reverse) ;
std::vector<int> t_over_as_up_ranking(const ALBP&albp);
std::vector<int> n_suc_ranking(const ALBP&albp);
std::vector<int> as_lb_ranking(const ALBP&albp);
std::vector<int> average_pw_ranking(const ALBP&albp);
std::vector<int> slack_ranking(const ALBP&albp);

void shallow_task_assignment( const ALBP&albp,  ALBPSolution& solution);
void sort_by_ranking(std::vector<int>& items, const std::vector<int>& ranking);
void task_oriented_assignment( const ALBP& albp,ALBPSolution& solution);
void calc_rpw(const ALBP &albp, std::vector<int>& weights, int i);
void calc_pw(const ALBP &albp, std::vector<int>& weights, int i);
ALBPSolution ranking_to_solution( int C, int N, const std::vector<int>& task_times, const std::vector<std::vector<int>>& raw_precedence, const std::vector<int>& ranking);
int count_violations(const ALBP&albp, const std::vector<int>& task_assignment);
std::vector<ALBPSolution>  priority_solve_salbp_2( int S, int N, const std::vector<int>& task_times, const std::vector<std::vector<int>>& raw_precedence,  int n_random =100, bool move_target = false, std::optional<unsigned int> seed =  std::nullopt) ;
ALBPSolution  priority_solve_salbp_1( const ALBP& albp,  int n_random =100, std::optional<unsigned int> seed =  std::nullopt, std::optional<double> time_limit=  std::nullopt);
std::vector<ALBPSolution>  priority_solve_salbp_1( int C, int N, const std::vector<int>& task_times, const std::vector<std::vector<int>>& raw_precedence,  int n_random =100, std::optional<unsigned int> seed =  std::nullopt, std::optional<double> time_limit=  std::nullopt) ;
#endif //SALBP_BASICS_H
