//
// Created by Joseph Thompson on 2026-11-16.
//

#ifndef LBS_H
#define LBS_H
#include <vector>


#include "../albp_solution.h"
#include "../ALBP.h"

int calc_salbp_1_bin_lbs(const std::vector<int> & task_times, int C);
int calc_salbp_1_lbs(const ALBP& albp);
int calc_lb_1(const std::vector<int>& task_time, int C);
int ht_lbs(const ALBP& albp,
              const std::vector<double>& heads,
              const std::vector<double>& tails);
float calc_lb_2(const std::vector<int> &task_time, int C);
int calc_lb_3(const std::vector<int>& task_time, int C);
int calc_lb_6(const std::vector<int>& task_time, int C);
std::tuple<int, int, int, bool, float> calc_lb_6_tup(const std::vector<int>& task_times,int C);
int calc_salbp_2_lbs(const std::vector<int>& task_time, int S);
int calc_salbp_2_ub(const std::vector<int>& task_time, int S);
std::vector<float> get_heads(const ALBP& albp, bool alreadyTopo);
std::vector<float> get_tails(const ALBP& albp, bool alreadyTopo);
std::pair<std::vector<float>, std::vector<int>> correct_heads_rpw(const ALBP &albp, std::vector<float> &heads,
                                                              const std::vector<int> &new_children,
                                                              const std::vector<int> &topo_pos, std::vector<int> &rpw);

std::pair<std::vector<float>, std::vector<int>> correct_tails_pw(const ALBP &albp, std::vector<float> &tails,
                                                              const std::vector<int> &new_parents,
                                                              const std::vector<int> &topo_pos, std::vector<int> &pw);

#endif //LBS_H
