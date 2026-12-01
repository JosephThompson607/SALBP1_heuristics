//
// Created by Joseph Thompson on 2026-11-16.
//

#include "sualbsp.h"
#include <iostream>
#include <fstream>
#include <ranges>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>


//If is one indexed, fixes setup times
SUALBSP::SetupMap normalize_setup(
    const SUALBSP::SetupMap& setup,
    bool is_one_indexed
) {
    if (!is_one_indexed)
        return setup;

    SUALBSP::SetupMap result;
    for (const auto& [tasks, time] : setup) {
        result[{tasks.first - 1, tasks.second - 1}] = time;
    }
    return result;
}


SUALBSP::SUALBSP(
    const int C_,
    const int S_,
    const int N_,
    const std::vector<int>& task_times_,
    const std::vector<std::vector<int>>& raw_precedence,
    const SetupMap& setup_forward_,
    const SetupMap& setup_backward_,
    bool reverse,
    bool light,
    bool is_topological,
    bool is_one_indexed
)
    : ALBP(C_, S_, N_, task_times_, raw_precedence,
           reverse, light, is_topological, is_one_indexed),
      setup_forward(normalize_setup(setup_forward_, is_one_indexed)),
      setup_backward(normalize_setup(setup_backward_, is_one_indexed))
{}



SUALBSP::SetupMap reverse_setup(const SUALBSP::SetupMap& orig) {
    SUALBSP::SetupMap rev;
    rev.reserve(orig.size());

    for (const auto& [key, value] : orig) {
        rev.emplace(std::pair<int, int>{key.second, key.first}, value);
    }

    return rev;
}


bool SUALBSP::loadFromFile(const std::string &filename) {
        std::ifstream infile(filename);
    if (!infile.is_open()) {
        std::cerr << "Error: cannot open file " << filename << std::endl;
        return false;
    }
    //
    std::filesystem::path p(filename);
    name = p.filename().string();
    std::string line;
    enum Section { None, NumTasks, OrderStrength, CycleTime, TaskTimes, Precedences ,    SetupForward,
    SetupBackward,} section = None;

    while (std::getline(infile, line)) {
        // Trim whitespace including \r and \n
        line.erase(line.find_last_not_of(" \t\r\n") + 1);
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        if (line.empty()) continue;
        if (line == "<number of tasks>") {
            section = NumTasks;
            continue;
        }
        if (line == "<order strength>") {
            // Skip order strength for now as it's not in the struct
            section = OrderStrength;
            continue;
        }
        if (line == "<cycle time>") {
            section = CycleTime;
            continue;
        }
        if (line == "<task times>") {
            section = TaskTimes;
            // prepare container
            task_time.assign(N, 0);
            continue;
        }
        if (line == "<precedence relations>") {
            section = Precedences;
            // initialize matrix
            prec_mat.assign(N * N, 0);
            dir_pred.resize(N);
            dir_suc.resize(N);
            continue;
        }
        else if (line == "<setup times forward>") {
            section = Section::SetupForward;
        }
        else if (line == "<setup times backward>") {
            section = Section::SetupBackward;
        }
        if (line == "<end>") {
            break;
        }

        std::istringstream iss(line);
        if (section == NumTasks) {
            iss >> N;
        }
        else if (section == CycleTime) {
            iss >> C;
        }
        else if (section == TaskTimes) {
            int id, t;
            if ((iss >> id >> t)) {
                if (id >= 1 && id <= N)
                    task_time[id - 1] = t;
            }
        }
        else if (section == Precedences) {
            // format: u,v
            int u, v;
            char comma;
            if ((iss >> u >> comma >> v) && comma == ',') {
                if (u >= 1 && u <= N && v >= 1 && v <= N) {
                    precedence_relations.push_back({u-1, v-1});
                    prec_mat[(u - 1) * N + (v - 1)] = 1;
                    dir_suc[u - 1].push_back(v-1);
                    dir_pred[v-1].push_back(u-1);
                }
            }
        }
        else if ((section == SetupForward)|| (section == SetupBackward))
    {
            int i, j, value;
            char comma, colon;

            std::istringstream iss(line);
            iss >> i >> comma >> j >> colon >> value;

            if (section == SetupForward) {
                setup_forward[{i - 1, j - 1}] = value;
            } else {
                setup_backward[{i - 1, j - 1}] = value;
            }

        }

    }

    infile.close();
    // Calculate transitive closure
    calc_trans_closure();
    return true;
}
SUALBSP SUALBSP::reverse() const {
    //Sets up direct preds/sucs
    SUALBSP r = *this;          // copies everything; we fix the direction-dependent parts below
    r.clear_tracking();      // undo-tracking from the original must not carry over

    std::swap(r.dir_pred, r.dir_suc);
    std::swap(r.pred, r.suc);

    for (auto& rel : r.precedence_relations) {
        std::swap(rel.parent, rel.child);
    }

    auto transpose_in_place = [&](std::vector<int>& m) {
        if (m.size() != static_cast<size_t>(N) * N) return;   // empty if built with light=true
        for (int i = 0; i < N; ++i)
            for (int j = i + 1; j < N; ++j)
                std::swap(m[i * N + j], m[j * N + i]);
    };
    transpose_in_place(r.prec_mat);
    transpose_in_place(r.t_close_mat);
    r.setup_forward  = reverse_setup(setup_forward);
    r.setup_backward = reverse_setup(setup_backward);
    return r;
}
//Gets forward setup time, returns 0 if not found
int SUALBSP::setup_f(int i, int j) const {
    auto it = setup_forward.find({i, j});
    return it == setup_forward.end() ? 0 : it->second;
}
//Gets back setup time, returns 0 if not found
int SUALBSP::back_setup_f(int i, int j) const {
    auto it = setup_backward.find({i, j});
    return it == setup_backward.end() ? 0 : it->second;
}


SUALBSP SUALBSP::type_1(int C_, int N_, const std::vector<int>& task_times_, const std::vector<std::vector<int>>& raw_precedence, SetupMap setup_forward, SetupMap setup_backward, const bool reverse, const bool light, const bool is_topological, bool
                        is_one_indexed) {
    int S_ub = N_;
    return SUALBSP(C_, S_ub, N_, task_times_, raw_precedence, setup_forward,setup_backward, light, is_topological, is_one_indexed);
}
