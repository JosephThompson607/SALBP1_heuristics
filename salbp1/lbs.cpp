//
// Created by Joseph Thompson on 2026-11-16.
//

#include "lbs.h"

#include <algorithm>
#include <map>

#include "../ALBP.h"
#include <numeric>

#include "salbp_basics.h"

int insert_first_station(int task_time, std::vector<int>& station_loads, const int C) {
    for (int & station_load : station_loads) {
        if (station_load + task_time <=C) {
            station_load = station_load + task_time;
            return 0;
        }
    }
    return 1;
}

int calc_lb_1(const std::vector<int>& task_time, const int C) {
    int lb_1 = std::accumulate(task_time.begin(), task_time.end(), 0);
    lb_1 = (lb_1 + C - 1) / C; // ceil(lb_1 / C)
    return lb_1;
}

float calc_lb_2(const std::vector<int> &task_time, const int C) {
    float red_count = 0.0; //tasks over C/2
    float blue_count = 0.0; // tasks  equal to C/2
    for (const auto& task : task_time) {
        if (static_cast<double>(task) > static_cast<double>(C)/2) {
            red_count += 1.0;
        }
        else  if (static_cast<double>(task) == static_cast<double>(C)/2){
            blue_count += 1.0;
        }
    }
    return red_count + (blue_count)/2;
}

int calc_lb_3(const std::vector<int>& task_time, const int C) {
    int bigs = 0; //tasks over C/2
    int two_thirds = 0;
    int meds = 0; // tasks under or equal to C/2
    int one_thirds = 0;
    for (const auto& task : task_time) {
        if (static_cast<double>(task) > static_cast<double>(C)*2/3) {
            ++bigs;
        }
        else if (static_cast<double>(task) == static_cast<double>(C)*2/3) {
            ++two_thirds;
        }
        else if (static_cast<double>(task) > static_cast<double>(C)*1/3) {
            ++meds;
        }
        else if (static_cast<double>(task) == static_cast<double>(C)*1/3) {
            ++one_thirds;
        }
    }
    int lb_3 = 0;
    float weights = bigs + 2.0/3.0 * two_thirds + 1.0/2.0 * meds + 1.0/3.0 * one_thirds;
    lb_3 = std::ceil( weights );
    return lb_3;
}



int calc_lb_6(const std::vector<int> & task_times, const int C){

    auto [d1, d2, d3, _, d3_prime] = calc_lb_6_tup(task_times, C);
    return d1+d2+d3;
}

std::tuple<int, int, int, bool, float> calc_lb_6_tup(
    const std::vector<int>& task_times,
    const int C
) {
/* lb six calculations with corrections for lb_4 usage*/
        std::vector<int> sorted = task_times;
    std::vector <int> station_loads;
    station_loads.reserve(task_times.size());
    std::sort(sorted.begin(), sorted.end());

    // Partition based on the ranges
    std::vector<int> large;  // C/2 to C (descending)
    std::vector<int> mid;  // C/3 to C/2 (ascending)
    std::vector<int> small;  // 0 to C/3 (ascending)


    int total_mid_time = 0;
    std::vector<int> q_high_sums;
    int q_high_sum_current_index = 0;
    std::map<int, std::pair<int, int>> large_times;  // key -> {sum, count}
    std::vector<float> d_q_prime;
    for (int val : sorted) {

            if (val > 1.0*C/2) {
                large.push_back(val);

                if (!large_times.empty() && large_times.rbegin()->first == val) {
                    large_times[val].first += val;   // Add to sum
                    large_times[val].second += 1;     // Increment count
                } else {
                    if (large_times.empty()) {
                        large_times[val] = {val, 1};  // sum = val, count = 1
                    } else {
                        int previous_largest = large_times.rbegin()->first;

                        auto [prev_sum, prev_count] = large_times[previous_largest];
                        large_times[val] = {val + prev_sum, prev_count + 1};
                    }
                }
            } else if (val > 1.0*C/3) {
                mid.push_back(val);
                total_mid_time += val;
            } else {
                small.push_back(val);
            }
        }


    // Reverse large for descending order
    std::reverse(large.begin(), large.end());
    int d1 = 0;
    for (int val : large) {
        station_loads.push_back(val);
        d1 ++;
    }
    int unassigned_mid = 0;

    for (int val : mid) {
        unassigned_mid+= insert_first_station(val, station_loads, C);
    }
    bool is_even = (unassigned_mid % 2 == 0);
    int d2 =( unassigned_mid + 2 -1 )/2;
    int d3 = 0;
    float d3_prime = 0;
    std::reverse(small.begin(), small.end());

    int q_bottom = 0;
    for (int val : small) {
        q_bottom += val;
        int q_top = total_mid_time;
        int large_size = 0;
        int min_above = -1;
        // Try to get q_top from large_times if possible
        if (!large_times.empty()) {
            auto it = large_times.upper_bound(C - val);
            if (it != large_times.end()) min_above = it->first;      // smallest task in J(1-q,1]
            if (it != large_times.begin()) {
                --it;
                q_top += it->second.first;
                large_size = it->second.second;
            }
        }

        float q_sums = 1.0*(q_bottom + q_top )/ C - large_size - d2;
        if (q_sums > 1e-6f) { //Guarding against roundingn error
            float up   = std::ceil(q_sums - 1e-6f);
            float corr = up - q_sums;
            if (min_above >= 0) corr = std::max(corr, 1.f - static_cast<float>(min_above) / C);
            d3       = std::max(d3, int(up));
            d3_prime = std::max(d3_prime, up - corr); //compare against previous largest
        }

    }
    return {d1, d2, d3, is_even, d3_prime};

}
int calc_salbp_1_bin_lbs(std::vector<int> const &task_times, int C){
    int lb_1 = calc_lb_1(task_times, C);
    int lb_6 = calc_lb_6(task_times, C);
    int lb = std::max(lb_1, lb_6);
    return lb;
}
int calc_salbp_1_lbs(const ALBP& albp) {
    int lb_1 = calc_lb_1(albp.task_time, albp.C);
    int lb_6 = calc_lb_6(albp.task_time, albp.C);
    return std::max(lb_1, lb_6);
}
// Bounds 4 and 5 from Scholl (1999)
int ht_lbs(const ALBP& albp,
              const std::vector<double>& heads,
              const std::vector<double>& tails) {
    const auto& t_times = albp.task_time;
    const double C = static_cast<double>(albp.C);
    const int n = static_cast<int>(heads.size());

    // Indices sorted by heads, descending (stable, like Python's sorted)
    std::vector<int> h_or(n);
    std::iota(h_or.begin(), h_or.end(), 0);
    std::stable_sort(h_or.begin(), h_or.end(),
                     [&](int a, int b) { return heads[a] > heads[b]; });

    double lb_4_heads = 0.0;
    double lb_5 = 0.0;
    double prev = 0.0;
    for (int i : h_or) {
        const double t = t_times[i] / C;
        lb_4_heads = std::max(t + heads[i] + prev, lb_4_heads);
        lb_5 = std::max(heads[i] + t + tails[i], lb_5);
        prev += t;
    }

    // Indices sorted by tails, descending
    std::vector<int> t_or(n);
    std::iota(t_or.begin(), t_or.end(), 0);
    std::stable_sort(t_or.begin(), t_or.end(),
                     [&](int a, int b) { return tails[a] > tails[b]; });

    double lb_4_tails = 0.0;
    prev = 0.0;
    for (int i : t_or) {
        const double t = t_times[i] / C;
        lb_4_tails = std::max(t + tails[i] + prev, lb_4_tails);
        prev += t;
    }

    // Small epsilon so 3.0000000000004 doesn't round up to 4
    constexpr double eps = 1e-9;
    return static_cast<int>(std::ceil(std::max({lb_4_heads, lb_4_tails, lb_5}) - eps));
}



int calc_salbp_2_lb_1(const std::vector<int>& task_time, const int S) {
    return (std::accumulate(task_time.begin(), task_time.end(), 0)+ S-1)/ S;
}

int calc_salbp_2_lb_2(const std::vector<int>& task_time) {
    return ( *std::max_element(task_time.begin(),task_time.end()));
}

int calc_salb_2_lb_3(const std::vector<int>& task_time, const int S) {
    std::vector<int> sorted = task_time;
    std::sort(sorted.begin(), sorted.end());
    int hole_size = size(task_time)/S;
    return std::accumulate(sorted.begin(), sorted.begin()+hole_size, 0) ;
}
int calc_salbp_2_lbs(const std::vector<int>& task_time, const int S) {
    std::vector<int> lbs = {calc_salbp_2_lb_1(task_time,S), calc_salbp_2_lb_2(task_time), calc_salb_2_lb_3(task_time,S)};
    return ( *std::max_element(lbs.begin(),lbs.end()));
}

int calc_salbp_2_ub(const std::vector<int>& task_time, int S) {
    int length = size(task_time);
    int up = 0;
    if (length ==1) return task_time[0]; //Only 1 element, C is its duration
    const int t_max = *std::max_element(task_time.begin(),task_time.end());
    const int t_sum = std::accumulate(task_time.begin(), task_time.end(), 0);
    if (length % 2 == 0) {
        up = (2 * t_sum + S-1)/ S;
    }
    else {
        up = (2 * t_sum + S-1) / (S +1);
    }
    return std::max(t_max, up);
}

void calculate_head(const ALBP &albp, std::vector<float> &heads, const int i) {
    std::vector<int>pred_task_times;
    pred_task_times.reserve(albp.pred[i].size());
    float lb_1 = 0;
    //This method uses the transitive closure succesors, which may be overkill TODO: refactor for dir_suc
    for (int j: albp.pred[i]) {
        lb_1+=1.0*albp.task_time[j]/albp.C;
        pred_task_times.push_back(albp.task_time[j]);
    }
    std::vector<int> order(albp.dir_pred[i]);
    std::sort(order.begin(), order.end(), [&](int a, int b){ return heads[a] > heads[b]; });
    float run = 0,
            lb_4 = 0;
    for (int j : order) { run += float(albp.task_time[j]) / albp.C; lb_4 = std::max(lb_4, run + heads[j]); }
    //lb 2 and 3
    float lb_2 = calc_lb_2(pred_task_times, albp.C);
    float lb_3 = calc_lb_3(pred_task_times, albp.C);
    if (static_cast<float>(albp.task_time[i])/albp.C < 2.0/3 ){
        lb_3 -= 1.0/3;
    }
    if (static_cast<float>(albp.task_time[i])/albp.C < 0.5 && (lb_2 == std::floor(lb_2))) {
        lb_2 -= 1.0/2;
    }

    auto [d1, d2, d3, is_even, d3_prime] = calc_lb_6_tup(pred_task_times, albp.C);
    float lb_6 =0;
    if (d3==0) {
        if (is_even){
            if (d1 == 0) {
                lb_6 = static_cast<float>(d1+d2+d3) -1./3.0;
            }
            else {
                lb_6 = static_cast<float>(d1+d2+d3) -0.5;
            }
        }
        else {
            lb_6 = static_cast<float>(d1+d2+d3) -2./3.0;
        }
    }
    else {
        lb_6 = d1+d2+d3_prime;
    }

    //std::cout << "lb_1: " << lb_1 << " lb_2 " << lb_2 <<  " lb_head: " << lb_4 << " lb_6 " << lb_6 <<std::endl;


    heads[i] = std::max({lb_1,lb_2, lb_3, lb_4, lb_6});
    if (static_cast<float>(albp.task_time[i])/albp.C + heads[i] > ceil(heads[i]) ){
        heads[i] = ceil(heads[i]);

    }
}


std::vector<float> get_heads(const ALBP& albp,const bool alreadyTopo) {
    std::vector<float> heads(albp.N, 0);
    std::vector<int> top_sort(albp.N);
    std::iota(top_sort.begin(), top_sort.end(), 0);
    if (!alreadyTopo) {
        top_sort = get_topo_sort(albp.dir_pred, albp.dir_suc); //unessessary if albp is already formatted with a topo order
    }
    for (int k=0; k < albp.task_time.size(); k++) {
        const int i = top_sort[k];
        calculate_head(albp, heads, i);
    }
    return heads;
}


//updates heads information for nodes downstream of an added edge
std::pair<std::vector<float>, std::vector<int>> correct_heads_rpw(const ALBP &albp, std::vector<float> &heads,
                                                              const std::vector<int> &new_children,
                                                              const std::vector<int> &topo_pos, std::vector<int> &rpw) {
    std::vector<char> seen(albp.N, 0);
    std::vector<int> todo;
    for (int j : new_children) {
        if (!seen[j]) {
            seen[j] = 1; todo.push_back(j);
        }
        for (int s : albp.suc[j]) if (!seen[s]) { seen[s] = 1;

            todo.push_back(s); }
    }
    std::sort(todo.begin(), todo.end(), [&](int a, int b){ return topo_pos[a] < topo_pos[b]; });
    for (const int t : todo) {
        calculate_head(albp, heads, t);
        calc_rpw(albp, rpw, t);
    }
    return {heads, rpw};
}



void calculate_tail(const ALBP &albp, std::vector<float> &tails, const int i) {
    std::vector<int>suc_task_times;
    suc_task_times.reserve(albp.suc[i].size());
    float lb_1 = 0;
    //This method uses the transitive closure succesors, which may be overkill TODO: refactor for dir_suc
    for (int j: albp.suc[i]) {
        lb_1+=1.0*albp.task_time[j]/albp.C;
        suc_task_times.push_back(albp.task_time[j]);

    }
    std::vector<int> order(albp.dir_suc[i]);
    std::sort(order.begin(), order.end(), [&](int a, int b){ return tails[a] > tails[b]; });
    float run = 0,
            lb_4 = 0;
    for (int j : order) { run += float(albp.task_time[j]) / albp.C; lb_4 = std::max(lb_4, run + tails[j]); }
    float lb_2 = calc_lb_2(suc_task_times, albp.C);
    float lb_3 = calc_lb_3(suc_task_times, albp.C);
    if (static_cast<float>(albp.task_time[i])/albp.C < 2.0/3) {
        lb_3 -= 1.0/3;
    }
    if (static_cast<float>(albp.task_time[i])/albp.C < 0.5 && (lb_2 == std::floor(lb_2))) {
        lb_2 -= 1.0/2;
    }
    auto [d1, d2, d3, is_even, d3_prime] = calc_lb_6_tup(suc_task_times, albp.C);
    float lb_6 =0;
    if (d3 ==0) {
        if (is_even){
            if (d1 == 0) {
                lb_6 = static_cast<float>(d1+d2+d3) -1./3.0;
            }
            else {
                lb_6 = static_cast<float>(d1+d2+d3) -0.5;
            }
        }
        else {
            lb_6 = static_cast<float>(d1+d2+d3) -2./3.0;
        }
    }
    else {
        lb_6 = d1+d2+d3_prime;
    }


    tails[i] = std::max({lb_1,lb_2, lb_3, lb_4, lb_6});

    if (static_cast<float>(albp.task_time[i])/albp.C + tails[i] > ceil(tails[i]) ){
        tails[i] = ceil(tails[i]);

    }
}

std::vector<float> get_tails(const ALBP& albp,const bool alreadyTopo) {
    std::vector<float> tails(albp.N, 0);
    std::vector<int> top_sort(albp.N);
    std::iota(top_sort.begin(), top_sort.end(), 0);
    if (!alreadyTopo) {
        top_sort = get_topo_sort(albp.dir_pred, albp.dir_suc); //unessessary if albp is already formatted with a topo order
    }
    for (int k = albp.N - 1; k >= 0; --k) {
        const int i = top_sort[k];
        calculate_tail(albp, tails, i);
    }
    return tails;
}

//updates tails information for nodes upstream of an added edge
std::pair<std::vector<float>, std::vector<int>> correct_tails_pw(const ALBP &albp, std::vector<float> &tails,
                                                                const std::vector<int> &new_parents,
                                                                const std::vector<int> &topo_pos, std::vector<int> &pw) {
    std::vector<char> seen(albp.N, 0);
    std::vector<int> todo;
    for (int s : new_parents) {
        if (!seen[s]) { seen[s] = 1; todo.push_back(s); }
        for (int p : albp.pred[s])
            if (!seen[p]) { seen[p] = 1; todo.push_back(p); }
    }
    // tails depend on successors, so process later tasks first
    std::sort(todo.begin(), todo.end(),
              [&](int a, int b) { return topo_pos[a] > topo_pos[b]; });
    for (int t : todo) {

        calculate_tail(albp, tails, t);
        calc_pw(albp, pw, t);
    }
    return {tails, pw};
}