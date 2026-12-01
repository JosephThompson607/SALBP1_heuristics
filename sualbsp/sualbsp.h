//
// Created by Joseph Thompson on 2026-11-16.
//

#ifndef SUALBSP_H
#define SUALBSP_H
#include <unordered_map>

#include "../ALBP.h"



struct PairHash {
    std::size_t operator()(const std::pair<int, int>& p) const {
        const auto h1 = std::hash<int>{}(p.first);
        const auto h2 = std::hash<int>{}(p.second);
        return h1 ^ (h2 << 1);
    }
};






class SUALBSP :public ALBP{




    public:
    using SetupMap = std::unordered_map<std::pair<int, int>, int, PairHash>;


    SetupMap setup_forward;
    SetupMap setup_backward;


    SUALBSP(
             int C_,
             int S_,
             int N_,
            const std::vector<int>& task_times_,
            const std::vector<std::vector<int>>& raw_precedence,
            const SetupMap& setup_forward_,
            const SetupMap& setup_backward_,
            bool reverse = false,
            bool light = false,
            bool is_topological = false,
            bool is_one_indexed = true
            );

    SUALBSP type_1(int C_, int N_, const std::vector<int>& task_times_, const std::vector<std::vector<int>>& raw_precedence, SetupMap setup_forward, SetupMap setup_backward,  bool reverse,  bool light,  bool is_topological, bool
                  is_one_indexed) ;
    [[nodiscard]] SUALBSP reverse() const;
    [[nodiscard]] int setup_f(int i, int j) const ;
    [[nodiscard]] int back_setup_f(int i, int j) const ;
    bool loadFromFile(const std::string& filename);
    // setup times accessed with:
    // int setup = setup_forward[{i, j}];
    // int setup_b = setup_backward[{i, j}];

};



#endif //SUALBSP_H
