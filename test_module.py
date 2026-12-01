#!/usr/bin/env python3
"""
Test script for the SALBP1_heuristics compiled extension.

Organized into three parts:
    1. Setup            - locate/import the compiled module, solver call wrappers
    2. Unit tests        - exercise individual ALBP / ALBPSolution behaviors in isolation
    3. Regression tests  - run each heuristic solver end-to-end on a benchmark instance

Run directly:
    python test_salbp_heuristics.py
"""
import importlib.util
import math
import os
import sys
import time
from copy import deepcopy


# ===========================================================================
# 1. Setup: locate/import the compiled module, and thin wrappers around
#    each solver's keyword-argument plumbing.
# ===========================================================================

def import_salbp():
    """Locate and import the compiled SALBP1_heuristics extension.

    Returns the module, or None if it couldn't be imported (details are
    printed either way).
    """
    for build_dir in ("cmake-build-debug/", "build/"):
        if build_dir not in sys.path:
            sys.path.insert(0, build_dir)

    print(f"Python version: {sys.version}")
    print(f"Python path: {sys.path[:3]}...")
    print(f"current interpreter: {sys.executable}")

    build_dir = "cmake-build-debug/"
    print(f"Looking for module in: {build_dir}")
    print(f"Directory exists: {os.path.exists(build_dir)}")
    if os.path.exists(build_dir):
        print("Available files:")
        for f in sorted(os.listdir(build_dir)):
            if f.endswith(".so") or f.endswith(".pyd"):
                full_path = os.path.join(build_dir, f)
                print(f"  {f} (size: {os.path.getsize(full_path)} bytes)")

    try:
        import SALBP1_heuristics
        print("✅ Module imported successfully!")
        print(dir(SALBP1_heuristics))
        return SALBP1_heuristics
    except ImportError as e:
        print(f"❌ Import failed: {e}")
        spec = importlib.util.find_spec("SALBP1_heuristics")
        print(f"Module spec: {spec}")
        return None


def ils_call(salbp, cycle_time, task_times_list, precedence_list,
             max_iterations=1000, operation_probs=0.5, show_verbose=False, init_sol=None):
    """Solve SALBP-1 with Iterated Local Search. Returns None on error."""
    if init_sol is None:
        init_sol = []
    try:
        solution = salbp.ils_solve_SALBP1(
            C=cycle_time,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            max_iter=max_iterations,
            time_limit=20,
            op_probs=operation_probs,
            verbose=show_verbose,
            initial_solution=init_sol,
        )
        if show_verbose:
            print(f"Successfully solved SALBP1 with {len(task_times_list)} tasks and cycle time {cycle_time}")
        return solution
    except Exception as e:
        print(f"Error solving SALBP1 (ils): {e}")
        return None


def hoff_call(salbp, cycle_time, task_times_list, precedence_list):
    """Solve SALBP-1 with the Hoffmann heuristic. Returns None on error."""
    try:
        return salbp.hoff_solve_salbp1(
            C=cycle_time,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            alpha_iter=2,
            alpha_size=0.005,
            beta_iter=int(len(task_times_list) / 2),
            beta_size=0.005,
            reverse=True,
        )
    except Exception as e:
        print(f"Error solving SALBP1 (hoff): {e}")
        return None


def mhh_call(salbp, cycle_time, task_times_list, precedence_list):
    """Solve SALBP-1 with MHH. Returns None on error."""
    try:
        return salbp.mhh_solve_salbp1(
            C=cycle_time,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            alpha_schedule = [0.0,0.5],
            beta_schedule = [0, 0.5]
        )
    except Exception as e:
        print(f"Error solving SALBP1 (mhh): {e}")
        return None

def poke_mhh(salbp, cycle_time, task_times_list, precedence_list, alpha=None, beta=None, ranking=None, gamma=None, seed=None, do_sternatz=False):
    """Solve SALBP-1 with MHH, using alpha and beta schedules. Returns None on error."""
    try:
        sol_1 = salbp.mhh_solve_salbp1(
            C=cycle_time,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            alpha_schedule = alpha,
            beta_schedule = beta,
            gamma = gamma,
            task_priorities = ranking,
            seed = seed,
            do_sternatz = do_sternatz
        )


        return sol_1

    except Exception as e:
        print(f"Error solving SALBP1 (mhh): {e}")
        return None

def vdls_call(salbp, cycle_time, task_times_list, precedence_list):
    """Solve SALBP-1 with VDLS. Returns None on error."""
    try:
        return salbp.vdls_solve_salbp1(
            C=cycle_time,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            time_limit=1.5,
        )
    except Exception as e:
        print(f"Error solving SALBP1 (vdls): {e}")
        return None


def vdls_type2_call(salbp, S, task_times_list, precedence_list):
    """Solve SALBP-2 with VDLS. Returns None on error."""
    try:
        return salbp.vdls_solve_salbp2(
            S=S,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            time_limit=20,
        )
    except Exception as e:
        print(f"Error solving SALBP2 (vdls): {e}")
        return None


def priority_type1_call(salbp, C, task_times_list, precedence_list, n_random=3, time_limit=1):
    """Solve SALBP-1 with priority-rule salbp1. Returns None on error."""
    try:
        return salbp.priority_solve_salbp1(
            C=C,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            n_random=n_random,
            seed=42,
            time_limit=time_limit,
        )
    except Exception as e:
        print(f"Error solving SALBP1 (priority): {e}")
        return None


def priority_type2_call(salbp, S, task_times_list, precedence_list, move_target=False):
    """Solve SALBP-2 with priority-rule salbp1. Returns None on error."""
    try:
        return salbp.priority_solve_salbp2(
            S=S,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            n_random=3,
            move_target=move_target,
            seed=42,
        )
    except Exception as e:
        print(f"Error solving SALBP2 (priority): {e}")
        return None


def tabu_call(salbp, cycle_time, task_times_list, precedence_list, time_limit=1.0):
    """Solve SALBP-1 with Tabu search. Returns None on error."""
    try:
        return salbp.tabu_solve_salbp1(
            C=cycle_time,
            N=len(task_times_list),
            task_times=task_times_list,
            raw_precedence=precedence_list,
            time_limit=time_limit,
        )
    except Exception as e:
        print(f"Error solving SALBP1 (tabu): {e}")
        return None


# ===========================================================================
# 2. Unit tests: individual ALBP / ALBPSolution behaviors, in isolation.
# ===========================================================================

def test_solution_manipulation(salbp):
    """ALBPSolution: task_to_station, station_to_ranking, reverse."""
    solution = salbp.ALBPSolution(5)
    solution.n_stations = 4
    print(f"✅ Created ALBPSolution with {solution.n_tasks} tasks")

    print("Testing solution manipulation")

    solution.task_assignment = [1, 0, 3, 2, 1]
    solution.task_to_station()
    solution.station_to_ranking()
    actual = solution.station_assignments
    expected = [[1], [0, 4], [3], [2]]
    assert len(actual) == len(expected), (
        f"Length mismatch between station assignments and task assignments: {len(actual)} vs {len(expected)}"
    )
    for i, (actual_sublist, expected_sublist) in enumerate(zip(actual, expected)):
        assert actual_sublist == expected_sublist, (
            f"Mismatch at index {i} between station assignments and task assignments: {actual_sublist} vs {expected_sublist}"
        )

    assert len(solution.ranking) == solution.n_tasks, (
        f"Length mismatch between ranking and n_tasks: {len(solution.ranking)} vs {solution.n_tasks}"
    )
    correct_ranking = [1, 0, 4, 3, 2]
    for i in range(5):
        assert solution.ranking[i] == correct_ranking[i], "bad ranking"

    # Reverse functionality
    #[1, 0, 3, 2, 1]
    solution.reverse()
    assert solution.task_assignment == [2, 3, 0, 1, 2], f"Solution not reversed correctly {solution.task_assignment}"
    actual = solution.station_assignments
    expected.reverse()
    assert len(actual) == len(expected), (
        f"Length mismatch between station assignments and task assignments: {len(actual)} vs {len(expected)}"
    )
    for i, (actual_sublist, expected_sublist) in enumerate(zip(actual, expected)):
        assert actual_sublist == expected_sublist, (
            f"Mismatch at index {i} between station assignments and task assignments: {actual_sublist} vs {expected_sublist}"
        )
    solution.loads= [10,20,30,23, 45]
    solution.reverse()
    assert solution.loads[1] == 23, 'load in wrong spot'

    print("✅ basic solution manipulation passed!")


def test_lower_bounds(salbp):
    """calc_salbp_1_lb6 sanity check."""
    task_times = [8, 8, 7, 6, 5, 5, 3, 4, 3]
    C = 10
    lb_6 = salbp.calc_salbp_1_lb6(task_times, C)
    assert lb_6 == 6, f"LB 6 is not acting as expected. We wanted 6, we got {lb_6}"
    print("✅ lb tests passed!")


def test_reverse_precedence_matrix(salbp, C, task_times_list, precedence_list):
    """The 'reverse' flag on ALBP.type_1 should produce the transpose of the precedence matrix."""
    n = len(task_times_list)
    albp = salbp.ALBP.type_1(C, n, task_times_list, precedence_list, False)
    albp_rev = salbp.ALBP.type_1(C, n, task_times_list, precedence_list, True)
    for i in range(n):
        for j in range(n):
            assert albp.prec_mat[i * n + j] == albp_rev.prec_mat[j * n + i], (
                f"precedence matrix is not the transpose, see {i},{j}"
            )

    rev_albp= albp.reverse()
    rev_rev = rev_albp.reverse()
    for i in range(len(albp.dir_suc)):
        assert set(albp.dir_suc[i])== set(rev_rev.dir_suc[i]), f"dir suc set didn't match {albp.dir_suc[i]} , {rev_rev.dir_suc[i]}"
        assert set(albp.suc[i])== set(rev_rev.suc[i]), f"dir suc set didn't match {albp.suc[i]} , {rev_rev.suc[i]}"
        assert set(albp.dir_pred[i])== set(rev_rev.dir_pred[i]), f"dir suc set didn't match {albp.dir_pred[i]} , {rev_rev.dir_pred[i]}"
        assert set(albp.pred[i])== set(rev_rev.pred[i]), f"dir suc set didn't match {albp.pred[i]} , {rev_rev.pred[i]}"
    print("✅ Tested reverse function of ALBP")


def test_task_time_get_and_set(salbp):
    """Adding a precedence relation should update both the adjacency matrix
    and the transitive closure matrix."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    # Precedence relations [parent, child], one-indexed: 1 -> 3 -> 5, 2 -> 4
    raw_precedence = [[1, 3], [2, 4], [3, 5]]
    albp = salbp.ALBP.type_1(C=1000, N=N, task_times=task_times, raw_precedence=raw_precedence)
    assert albp.get_tt(0) == 12, "First task time is not expected value from getter"
    albp.set_tt(3, 20)
    assert albp.get_tt(3) == albp.task_time[3], "Disagreement between getter and task time array"
    assert albp.get_tt(3) == 20, "task time not expected value after setter"
    assert albp.is_pred(0, 4) == True, "task 1 should be predecessor of task 5"
    assert albp.is_dir_pred(0, 4) == False, "task 1 should not be direct predecessor of task 5"
    assert albp.is_dir_pred(0, 2) == True, "task 1 should not be direct predecessor of task 5"
    print("✅ albp access and mutation passed")

def test_add_precedence_relation(salbp):
    """Adding a precedence relation should update both the adjacency matrix
    and the transitive closure matrix."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    # Precedence relations [parent, child], one-indexed: 1 -> 3 -> 5, 2 -> 4
    raw_precedence = [[1, 3], [2, 4], [3, 5]]

    albp = salbp.ALBP.type_1(C=1000, N=N, task_times=task_times, raw_precedence=raw_precedence)
    albp.add_precedence_relation([2, 1], True)

    assert albp.t_close_mat[0 + 1] == 1, "1 did not get 2 as a successor in transitive closure"
    assert albp.t_close_mat[0 + 3] == 1, "1 did not get 4 as a successor in transitive closure"
    assert albp.t_close_mat[2 * 5 + 3] == 1, "3 did not get 4 as a successor in transitive closure"
    assert albp.prec_mat[2 * 5 + 1] == 1, "3 did not get 2 as a successor is adjacency matrix"
    albp.reset_added_relations()
    assert albp.t_close_mat[0 + 1] != 1, "1 still has 2 as a successor in transitive closure"
    assert albp.t_close_mat[0 + 3] != 1, "1  still has  4 as a successor in transitive closure"
    assert albp.t_close_mat[2 * 5 + 3] != 1, "3  still has  4 as a successor in transitive closure"
    assert albp.prec_mat[2 * 5 + 1] != 1, "3  still has  2 as a successor is adjacency matrix"
    albp.add_precedence_relation([2, 1], True)
    albp.clear_tracking()
    albp.reset_added_relations()
    assert albp.t_close_mat[0 + 1] == 1, "Tracking was cleared, 1 should have 2 as a successor"
    print("✅ tested precedence constraint insertion")

def test_get_critical_paths(salbp):
    """Depth/height should reflect the longest path (in edges) from any source
    to each node and from each node to any sink, with depth_pred/height_suc
    pointing to the neighbor that produced that longest path."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    # Precedence relations [parent, child], one-indexed: 1 -> 3 -> 5, 2 -> 4
    raw_precedence = [[1, 3], [2, 4], [3, 5]]

    albp = salbp.ALBP.type_1(C=1000, N=N, task_times=task_times, raw_precedence=raw_precedence)
    cp = albp.get_critical_paths()

    # depth[i] = # edges on the longest path from any source down to task i+1
    # Task1, Task2: sources -> depth 0
    # Task3: via Task1 -> depth 1
    # Task4: via Task2 -> depth 1
    # Task5: via Task1->Task3 -> depth 2
    assert cp.depth == [0, 0, 1, 1, 2], "Depth values incorrect"

    # height[i] = # edges on the longest path from task i+1 down to any sink
    # Task1: ->Task3->Task5 -> height 2
    # Task2: ->Task4 -> height 1
    # Task3: ->Task5 -> height 1
    # Task4, Task5: sinks -> height 0
    assert cp.height == [2, 1, 1, 0, 0], "Height values incorrect"

    # depth_pred[i]: predecessor that gave task i+1 its depth (-1 = source)
    assert cp.depth_pred == [-1, -1, 0, 1, 2], "Depth predecessor pointers incorrect"

    # height_suc[i]: successor that gave task i+1 its height (-1 = sink)
    assert cp.height_suc == [2, 3, 4, -1, -1], "Height successor pointers incorrect"

    print("✅ tested critical path (depth/height) calculation")

def test_ranking_solution(salbp):
    """Depth/height should reflect the longest path (in edges) from any source
    to each node and from each node to any sink, with depth_pred/height_suc
    pointing to the neighbor that produced that longest path."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    C = 18
    # Precedence relations [parent, child], one-indexed: 1 -> 3 -> 5, 2 -> 4
    raw_precedence = [[1, 3], [2, 4], [3, 5]]
    ranking = [3, 1, 0, 4, 2]
    sol = salbp.ranking_to_solution(C, N, task_times, raw_precedence, ranking )
    # depth[i] = # edges on the longest path from any source down to task i+1
    # Task1, Task2: sources -> depth 0
    # Task3: via Task1 -> depth 1
    # Task4: via Task2 -> depth 1
    # Task5: via Task1->Task3 -> depth 2
    assert sol.task_assignment == [1,0,2,0,3], "unexpected assignment"
    assert sol.ranking == [1,3,0,2,4], f"ranking is off: {ranking} "
    assert max(sol.loads) <= C, "Cycle time exceeded"
    # height[i] = # edges on the longest path from task i+1 down to any sink
    # Task1: ->Task3->Task5 -> height 2
    # Task2: ->Task4 -> height 1
    # Task3: ->Task5 -> height 1
    # Task4, Task5: sinks -> height 0


    print("✅ tested ranking solutions")
def test_get_path_stats(salbp):
    """Check summary statistics for a subset of tasks."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    raw_precedence = [[1, 3], [2, 4], [3, 5]]

    albp = salbp.ALBP.type_1(
        C=1000,
        N=N,
        task_times=task_times,
        raw_precedence=raw_precedence
    )

    # Tasks 1, 3, 5 (0-indexed: 0, 2, 4)
    stats = albp.get_path_stats([0, 2, 4])

    assert stats.total == 45
    assert stats.total_sq == 693
    assert stats.min == 12
    assert stats.max == 18
    assert stats.mean == 15
    assert stats.variance == 6
    print("✅ tested path statistics calculation")


def test_list_incomperables(salbp, cycle_time, task_times_list, precedence_list):
    """Check summary statistics for a subset of tasks."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    raw_precedence = [[1, 3], [2, 4], [3, 5]]

    albp = salbp.ALBP.type_1(
        C=18,
        N=N,
        task_times=task_times,
        raw_precedence=raw_precedence
    )
    from collections import Counter
    heads = salbp.get_heads(albp, False)
    tails = salbp.get_tails(albp, False)
    banned_edges = []
    previous_solution = [0, 1, 2, 3,4 ]
    # Tasks 1, 3, 5 (0-indexed: 0, 2, 4)
    # Incomparables list_incomparables_albp(
    #     const ALBP& albp,
    # const std::vector<std::vector<int>>& banned_edges = {},
    # const std::vector<int>& prev_sol = {},
    # const std::vector<double>& heads = {},
    # const std::vector<double>& tails = {},
    # int ub = 0
    # );
    results = salbp.list_incomparables_albp(albp, banned_edges, previous_solution, heads, tails, ub = 5 )
    counter1 = Counter(tuple(x) for x in results.valid_edges)
    counter2 = Counter(tuple(x) for x in [[1, 0], [2, 1], [3, 2], [4, 3]])
    assert counter1 == counter2, f"incomperable edges are incorrect {results.valid_edges}"
    # filter: pass one candidate edge (1-based), and the prev solution picks the direction
    res = salbp.filter_incomparables_albp(albp, [(0, 1)], [], previous_solution, heads, tails, 5)
    assert [tuple(e) for e in res.valid_edges] == [(1, 0)]

    # swap the order of tasks 1 and 2 in the solution and the edge flips
    res = salbp.filter_incomparables_albp(albp, [(0, 1)], [], [1, 0, 2, 3, 4], heads, tails, 5)
    assert [tuple(e) for e in res.valid_edges] == [(0, 1)]
    albp2 = salbp.ALBP.type_1(C=cycle_time, N=len(task_times_list), task_times= task_times_list, raw_precedence= precedence_list)
    heads = salbp.get_heads(albp2, False)
    tails = salbp.get_tails(albp2, False)
    prev_sol = [0, 0, 0, 3, 0, 6, 8, 0, 1, 3, 6, 5, 0, 8, 1, 0, 6, 6, 9, 5, 0, 1, 12, 10, 2, 7, 4, 10, 9, 10, 10, 2, 7, 4, 11, 11, 4, 8, 11, 11, 10, 4, 12, 11, 9, 12, 12, 12, 11, 5]
    results = salbp.list_incomparables_albp(albp2, banned_edges, prev_sol, heads, tails, ub = 13)
    for edge in results.valid_edges:
        assert (edge[0] <= albp2.N) and (edge[1] <= albp2.N), f'Edge {edge} not repsecting instance size'


    print("✅ tested incomparable edges")

def test_get_positional_weight(salbp):
    """Positional weight should equal each task's own time plus the times
    of all its transitive successors."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    # Precedence relations [parent, child], one-indexed: 1 -> 3 -> 5, 2 -> 4
    raw_precedence = [[1, 3], [2, 4], [3, 5]]

    albp = salbp.ALBP.type_1(C=1000, N=N, task_times=task_times, raw_precedence=raw_precedence)
    weights = salbp.get_positional_weight(albp)

    # Task 1: own(12) + successors 3(15) and 5(18)
    assert weights[0] == 45, "Task 1 positional weight incorrect"
    # Task 2: own(7) + successor 4(9)
    assert weights[1] == 16, "Task 2 positional weight incorrect"
    # Task 3: own(15) + successor 5(18)
    assert weights[2] == 33, "Task 3 positional weight incorrect"
    # Task 4: own(9), no successors
    assert weights[3] == 9, "Task 4 positional weight incorrect"
    # Task 5: own(18), no successors
    assert weights[4] == 18, "Task 5 positional weight incorrect"
    print("✅ tested positional weight calculation")


def test_get_reverse_positional_weight(salbp):
    """Reverse positional weight should equal each task's own time plus the
    times of all its transitive predecessors."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    # Precedence relations [parent, child], one-indexed: 1 -> 3 -> 5, 2 -> 4
    raw_precedence = [[1, 3], [2, 4], [3, 5]]

    albp = salbp.ALBP.type_1(C=1000, N=N, task_times=task_times, raw_precedence=raw_precedence)
    weights = salbp.get_reverse_positional_weight(albp)

    # Task 1: own(12), no predecessors
    assert weights[0] == 12, "Task 1 reverse positional weight incorrect"
    # Task 2: own(7), no predecessors
    assert weights[1] == 7, "Task 2 reverse positional weight incorrect"
    # Task 3: own(15) + predecessor 1(12)
    assert weights[2] == 27, "Task 3 reverse positional weight incorrect"
    # Task 4: own(9) + predecessor 2(7)
    assert weights[3] == 16, "Task 4 reverse positional weight incorrect"
    # Task 5: own(18) + predecessors 1(12) and 3(15) (transitive)
    assert weights[4] == 45, "Task 5 reverse positional weight incorrect"
    print("✅ tested reverse positional weight calculation")

def test_deepcopy(salbp):
    """deepcopy of an ALBP should be independent of the original."""
    task_times = [12, 7, 15, 9, 18]
    N = len(task_times)
    raw_precedence = [[1, 3], [2, 4], [3, 5]]

    albp = salbp.ALBP.type_1(C=1000, N=N, task_times=task_times, raw_precedence=raw_precedence)
    albp2 = deepcopy(albp)
    assert len(albp.task_time) == len(albp2.task_time), "Tasks do not line up with copy"

    albp.add_precedence_relation([2, 1])
    assert len(albp.precedence_relations) == len(albp2.precedence_relations) + 1, (
        f"new number of precedence relations appear to be incorrect: "
        f"{len(albp.precedence_relations)} vs {len(albp2.precedence_relations)}"
    )
    assert len(albp.dir_suc[2]) > len(albp2.dir_suc[2]), (
        "Wrong number of precedence constraints for copy after adding edge to original"
    )
    print("✅ tested copying")


def test_heads_and_tails(salbp, cycle_time, task_times_list, precedence_list):
    """get_heads / get_tails / get_topo_sort sanity checks."""
    albp = salbp.ALBP.type_1(cycle_time, len(task_times_list), task_times_list, precedence_list, False, False, False)
    rev_albp = albp.reverse()
    heads = salbp.get_heads(albp, False)
    tails = salbp.get_tails(albp, False)
    topo_sort = salbp.get_topo_sort(albp.dir_pred, albp.dir_suc)
    assert sum(albp.task_time) == albp.total_time, (
        f"task times {sum(albp.task_time)} should equal total time {albp.total_time}"
    )
    assert len(topo_sort) == len(task_times_list), "length of topological sort does not match"
    assert len(heads) == len(task_times_list), "number of heads does not match the number of tasks"
    assert len(tails) == len(task_times_list), "number of tails does not match the number of tasks"
    assert salbp.get_heads(albp) == salbp.get_tails(rev_albp), "heads and tails not respecting symmetry"

    ht_bounds = salbp.ht_lbs(albp, heads, tails)
    assert 0 <= ht_bounds <= 13, f"Ht bounds are not in expected range {ht_bounds}"

    ##Testing heads and tails respect the bounds
    opt_assignments = [0, 0, 0, 3, 0, 6, 8, 0, 1, 3, 6, 5, 0, 8, 1, 0, 6, 6, 9, 5, 0, 1, 12, 10, 2, 7, 4, 10, 9, 10, 10, 2, 7, 4, 11, 11, 4, 8, 11, 11, 10, 4, 12, 11, 9, 12, 12, 12, 11, 5]
    opt_assignments2 = [0, 0, 0, 4, 0, 6, 10, 0, 0, 3, 0, 5, 0, 7, 1, 11, 4, 0, 8, 6, 0, 2, 7, 9, 7, 1, 6, 11, 10, 1, 9, 11, 2, 8, 12, 1, 11, 5, 12, 9, 3, 10, 8, 12, 12, 11, 12, 12, 12, 12]
    for idx, task_time in enumerate(albp.task_time):
        p = task_time/cycle_time
        assert math.ceil(p + heads[idx]) <= (opt_assignments[idx]+1), f"heads not respecting optimal station assignment 1 task {idx} task time {task_time}, heads {heads[idx]}"
        assert math.ceil(p+ heads[idx]) <= (opt_assignments2[idx]+1), f"heads not respecting optimal station assignment 2 task {idx} task time {task_time}, heads {heads[idx]}"
        assert 14 - math.ceil(p + tails[idx])  >= (opt_assignments[idx]+1), "tails not respecting optimal station assignment 1"
        assert 14 - math.ceil(p + tails[idx])  >= (opt_assignments2[idx]+1), "tails not respecting optimal station assignment 2"
    pw = salbp.get_positional_weight(albp)
    rpw = salbp.get_reverse_positional_weight(albp)
        # Test incremental corrections after adding one edge (7, 12)
    parent, child = 6, 11

    new_albp = salbp.ALBP.type_1(
        cycle_time, len(task_times_list), task_times_list,
        precedence_list, False, False, False
    )
    new_albp.add_precedence_relation([parent, child])

    new_topo_sort = salbp.get_topo_sort(new_albp.dir_pred, new_albp.dir_suc)
    topo_pos = [0] * len(task_times_list)


    for pos, task in enumerate(new_topo_sort):
        topo_pos[task] = pos
    new_parents = [6]
    new_children =[11]


    corrected_heads, corr_rpw = salbp.correct_heads_rpw(
        new_albp, heads, new_children, topo_pos, rpw
    )
    corrected_tails, corr_pw = salbp.correct_tails_pw(
        new_albp, tails, new_parents, topo_pos, pw
    )

    expected_heads = salbp.get_heads(new_albp, False)
    expected_tails = salbp.get_tails(new_albp, False)
    expected_pw = salbp.get_positional_weight(new_albp)
    expected_rpw = salbp.get_reverse_positional_weight(new_albp)

    assert corrected_heads == expected_heads, (
        f"Heads mismatch: {corrected_heads} != {expected_heads}"
    )
    assert corrected_tails == expected_tails, (
        f"Tails mismatch: {corrected_tails} != {expected_tails}"
    )
    assert corr_rpw == expected_rpw, (
        f"rpw mismatch: {corr_rpw} != {expected_rpw}"
    )
    assert corr_pw == expected_pw, (
        f"pw mismatch: {corr_pw} != {expected_pw}"
    )
    print("✅ Tested heads and tails function of ALBP")

def test_feature_generation(salbp, cycle_time, task_times_list, precedence_list):
    """get_heads / get_tails / get_topo_sort sanity checks."""
    import numpy as np
    albp = salbp.ALBP.type_1(
        cycle_time, len(task_times_list), task_times_list,
        precedence_list, False, False, False
    )
    rev_albp = albp.reverse()

    heads = salbp.get_heads(albp, False)
    tails = salbp.get_tails(albp, False)
    pw = salbp.get_positional_weight(albp)
    rpw = salbp.get_reverse_positional_weight(albp)
    lb_6 = salbp.calc_salbp_1_lb6(task_times_list, cycle_time)

    ub = 13
    task_assignments = [
        0, 0, 0, 3, 0, 6, 8, 0, 1, 3, 6, 5, 0, 8, 1, 0, 6, 6, 9, 5,
        0, 1, 12, 10, 2, 7, 4, 10, 9, 10, 10, 2, 7, 4, 11, 11, 4, 8,
        11, 11, 10, 4, 12, 11, 9, 12, 12, 12, 11, 5
    ]

    results = salbp.list_incomparables_albp(
        albp, [], task_assignments, heads, tails, ub=ub
    )
    valid_edges = results.valid_edges

    column_names, features = salbp.fast_edge_stats(
        albp,
        valid_edges,
        pw,
        rpw,
        heads,
        tails,
        ub,
        lb_6,
        task_assignments
    )



    column_names, features = salbp.fast_edge_stats(
        albp, valid_edges, pw, rpw, heads, tails,
        ub, lb_6, task_assignments
    )

    # ---- Matrix structure ----
    assert features.shape == (len(valid_edges), 31)
    assert len(column_names) == 31
    assert len(set(column_names)) == 31
    assert np.isfinite(features).all()

    # ---- Column names ----
    expected_columns = [
        "par_pw_child_rpw_div_c",
        "par_rpw_child_pw_div_c",
        "par_t_chi_h_div_lb",
        "chi_t_par_h_div_lb",
        "pop_linkage",
        "solution_distance",
        "par_n_dir_sucs",
        "par_n_dir_preds",
        "par_degree",
        "par_share_descendants",
        "par_share_ancestors",
        "par_load_div_c",
        "chi_n_dir_sucs",
        "chi_n_dir_preds",
        "chi_degree",
        "chi_share_descendants",
        "chi_share_ancestors",
        "chi_load_div_c",
        "max_div_c",
        "min_div_c",
        "max_div_min",
        "OS",
        "AIP",
        "DOD",
        "DOC",
        "gap",
        "par_t_time_div_c",
        "chi_t_time_div_c",
        "sum_t_time_div_c",
        "parent",
        "child"
    ]
    assert column_names == expected_columns

    # ---- Graph-level feature checks ----
    C = cycle_time
    N = len(task_times_list)

    max_time = max(task_times_list)
    min_time = min(task_times_list)

    total_pred = sum(len(x) for x in albp.pred)
    total_dir_pred = sum(len(x) for x in albp.dir_pred)

    n_no_pred = sum(len(x) == 0 for x in albp.pred)
    n_no_suc = sum(len(x) == 0 for x in albp.suc)

    OS = 2 * total_pred / (N * (N - 1))
    AIP = total_dir_pred / N

    DOD_den = total_dir_pred + n_no_pred - 1
    DOD = 1 - (total_dir_pred + n_no_pred - N) / DOD_den if DOD_den else 0

    DOC_den = total_dir_pred + n_no_suc - 1
    DOC = 1 - (total_dir_pred + n_no_suc - N) / DOC_den if DOC_den else 0

    graph_features = {
        "max_div_c": max_time / C,
        "min_div_c": min_time / C,
        "max_div_min": max_time / (min_time + 0.001),
        "OS": OS,
        "AIP": AIP,
        "DOD": DOD,
        "DOC": DOC,
        "gap": (ub - lb_6) / (lb_6 + 0.00001),
    }

    for name, expected in graph_features.items():
        idx = column_names.index(name)
        np.testing.assert_allclose(features[:, idx], expected, rtol=1e-9)

    # ---- Edge-level feature checks ----
    station_loads = np.zeros(ub)
    for task, station in enumerate(task_assignments):
        station_loads[station] += task_times_list[task]

    for i, (parent, child) in enumerate(valid_edges):
        p = parent
        c = child

        p_out = len(albp.dir_suc[p])
        p_in = len(albp.dir_pred[p])
        c_out = len(albp.dir_suc[c])
        c_in = len(albp.dir_pred[c])

        p_anc = len(albp.pred[p])
        p_des = len(albp.suc[p])
        c_anc = len(albp.pred[c])
        c_des = len(albp.suc[c])

        p_time = task_times_list[p]
        c_time = task_times_list[c]

        expected = {
            "par_pw_child_rpw_div_c": (pw[p] + rpw[c]) / C,
            "par_rpw_child_pw_div_c": (rpw[p] + pw[c]) / C,
            "par_t_chi_h_div_lb": (heads[c] + tails[p]) / lb_6,
            "chi_t_par_h_div_lb": (heads[p] + tails[c]) / lb_6,
            "pop_linkage": (p_anc + c_des) / N,
            "solution_distance": abs(task_assignments[p] - task_assignments[c]) / ub,
            "par_n_dir_sucs": p_out,
            "par_n_dir_preds": p_in,
            "par_degree": p_out + p_in,
            "par_share_descendants": p_des / N,
            "par_share_ancestors": p_anc / N,
            "par_load_div_c": station_loads[task_assignments[p]] / C,
            "chi_n_dir_sucs": c_out,
            "chi_n_dir_preds": c_in,
            "chi_degree": c_out + c_in,
            "chi_share_descendants": c_des / N,
            "chi_share_ancestors": c_anc / N,
            "chi_load_div_c": station_loads[task_assignments[c]] / C,
            "par_t_time_div_c": p_time / C,
            "chi_t_time_div_c": c_time / C,
            "sum_t_time_div_c": (p_time + c_time) / C,
            "parent": p,
            "child": c,
        }

        for name, value in expected.items():
            idx = column_names.index(name)
            np.testing.assert_allclose(
                features[i, idx], value,
                rtol=1e-5, atol=1e-5,
                err_msg=f"Edge {(parent, child)}, feature {name}"
            )

    print("✅ Tested feature generation function")

# ===========================================================================
# 3. Regression tests: run each solver end-to-end on the benchmark instance.
# ===========================================================================

def test_ils(salbp, C, t_times, precs):
    start = time.time()
    results = ils_call(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs, max_iterations=1000)
    assert sum(results.loads) == sum(t_times), 'Task times mismatched with loads'
    assert max(results.loads) <= C, 'Max load greater than cycle time'
    print(f"✅ Created ALBPSolution using ils with {results.n_stations} stations in {time.time() - start} seconds")


def test_tabu(salbp, C, t_times, precs):
    start = time.time()
    results = tabu_call(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs, time_limit=3)
    assert sum(results.loads) == sum(t_times), 'Task times mismatched with loads'
    assert max(results.loads) <= C, 'Max load greater than cycle time'
    print(f"✅ Created ALBPSolution using tabu with {results.n_stations} stations in {time.time() - start} seconds")


def test_priority_type1(salbp, C, t_times, precs):
    start = time.time()
    results = priority_type1_call(salbp, C, task_times_list=t_times, precedence_list=precs)
    print(f"✅ Created ALBPSolution using priority in {time.time() - start} seconds")


def test_priority_type1_timed(salbp, C, t_times, precs):
    start = time.time()
    results = priority_type1_call(salbp, C, task_times_list=t_times, precedence_list=precs,
                                  n_random=1_000_000, time_limit=0.90)
    for result in results:
        assert sum(result.loads) == sum(t_times), 'Task times mismatched with loads'
        assert max(result.loads) <= C, 'Max load greater than cycle time'
    print(f"✅ Created timed ALBPSolution using priority in {time.time() - start} seconds "
          f"and {len(results)} results")


def test_priority_type2(salbp, t_times, precs):
    start = time.time()
    results = priority_type2_call(salbp, 20, task_times_list=t_times, precedence_list=precs, move_target=True)
    print(f"✅ Created SALBP2 solutions using priority in {time.time() - start} seconds")
    # for result in results:
    #     print(f"    here is the method {result.method} with the cycle time {result.cycle_time}")


def test_hoff(salbp, C, t_times, precs):
    start = time.time()
    results = hoff_call(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs)
    assert sum(results.loads) == sum(t_times), 'Task times mismatched with loads'
    assert max(results.loads) <= C, 'Max load greater than cycle time'
    print(f"✅ Created ALBPSolution using hoff with {results.n_stations} stations in {time.time() - start} seconds")


def test_mhh(salbp, C, t_times, precs):
    start = time.time()
    results = mhh_call(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs)
    assert sum(results.loads) == sum(t_times), 'Task times mismatched with loads'
    assert max(results.loads) <= C, 'Max load greater than cycle time'
    print(f"✅ Created ALBPSolution using mhh with {results.n_stations} stations in {time.time() - start} seconds")
    # print("here are the station loads", results.loads)

def test_alpha_beta_mhh(salbp, C, t_times, precs):
    start = time.time()
    results1 = poke_mhh(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs)
    results2 = poke_mhh(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs, alpha = [0.2], beta=[0.2])
    results3 = poke_mhh(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs, alpha = [0], beta=[1.0])
    assert sum(results1.loads) == sum(results2.loads), "sum of loads does not match"
    assert max(results2.loads) <= C, f'Max load greater than cycle time for results 2: {results2.loads}'
    assert max(results3.loads) <= C, f'Max load greater than cycle time for results 3: {results3.loads}'

#print(f"✅ Created ALBPSolution using mhh (ALPHA BETA test) with {results1.n_stations} , {results2.n_stations} , {results3.n_stations}  stations in {time.time() - start} seconds")
    print(f"here are the station assignments {results1.task_assignment} , {results2.task_assignment} , {results3.task_assignment}")
    print(f"here are the station loads {results1.loads} , {results2.loads} , {results3.loads}")

def test_gamma_mhh(salbp, C, t_times, precs):
    start = time.time()
    results1 = poke_mhh(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs,gamma=0.5, seed=42)
    results2 = poke_mhh(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs, gamma=0.5, seed=42)
    results3 = poke_mhh(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs, gamma = 0.01, seed=42)
    assert sum(results1.loads) == sum(t_times), 'Task times mismatched with loads'
    assert max(results1.loads) <= C, 'Max load greater than cycle time'
    assert sum(results1.loads) == sum(results2.loads) ==sum(results3.loads) , "sum of loads does not match"
    assert results1.task_assignment == results2.task_assignment, "Seeding seems to not control the rng"
    assert results1.task_assignment != results3.task_assignment, "perturbations not working"
    print(f"✅ Created ALBPSolution using mhh (GAMMA TEST) with {results1.n_stations} , {results2.n_stations} , {results3.n_stations}  stations in {time.time() - start} seconds")
    # print(f"here are the station assignments {results1.task_assignment} , {results2.task_assignment} , {results3.task_assignment}")
    # print(f"here are the station loads {results1.loads} , {results2.loads} , {results3.loads}")

def rep_mhh_call(salbp, albp, station_assignments, added_edges, how,
                 max_attempts=1000, alpha=None, beta=None, gamma=None,
                 ranking=None, seed=None, do_sternatz=False):
    """Repair an infeasible SALBP-1 solution using MHH."""
    return salbp.rep_mhh_salbp1(
            albp=albp,
            station_assignments=station_assignments,
            added_edges=added_edges,
            how=how,
            max_attempts=max_attempts,
            alpha_schedule=alpha,
            beta_schedule=beta,
            gamma=gamma,
            task_priorities=ranking,
            seed=seed,
        do_sternatz = do_sternatz,
        )


def test_rep_mhh(salbp, C, t_times, precs):
    start = time.time()

    # Generate a feasible solution first.
    original = priority_type1_call(salbp, C, t_times, precs)[0]
    assert original is not None, "MHH failed to generate initial solution"
    assert sum(original.loads) == sum(t_times), "Initial solution has incorrect loads"
    assert max(original.loads) <= C, "Initial solution exceeds cycle time"

    # Add a precedence edge that makes the existing solution infeasible.
    new_prec = [13, 17]
    albp = salbp.ALBP.type_1(
        C=C,
        N=len(t_times),
        task_times=t_times,
        raw_precedence=precs,
    )
    albp.add_precedence_relation(new_prec)
    print("original station assignments", original.station_assignments)
    for how in ("left", "center", "right", "full"):
        if how=="full":
            result = rep_mhh_call(
                salbp,
                albp,
                [],
                [],
                how,
                do_sternatz=True
            )
        else:
            result = rep_mhh_call(
                salbp,
                albp,
                original.station_assignments,
                [new_prec],
                how,
            )

        assert result is not None, f"Repair failed for direction '{how}'"
        assert sum(result.loads) == sum(t_times), (
            f"Task times mismatched with loads for direction '{how}'"
        )
        assert (result.n_violations==0 ), "Precedence constraints are violated"
        assert max(result.loads) <= C, (
            f"Max load greater than cycle time for direction '{how}': {result.loads}"
        )
        assert len(result.task_assignment) == len(t_times), (
            f"Incorrect task assignment length for direction '{how}'"
        )

        print(
            f"✅ Created repaired ALBPSolutions using rep_mhh {how} {result.n_stations} \
            in {time.time() - start} seconds")


def test_priority_change_mhh(salbp, C, t_times, precs):
    start = time.time()
    results1 = poke_mhh(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs)
    results2 = poke_mhh(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs, ranking = list(range(len(t_times), -1, -1)))
    assert sum(results1.loads) == sum(results2.loads), "sum of loads does not match"
    assert sum(results1.loads) == sum(t_times), 'Task times mismatched with loads'
    assert max(results1.loads) <= C, 'Max load greater than cycle time'
    assert results2.task_assignment != results1.task_assignment, 'task time change seems to fail'
    print(f"✅ Created ALBPSolution using mhh with {results1.n_stations} , {results2.n_stations} ,  stations in {time.time() - start} seconds")
    # print(f"here are the station assignments {results1.task_assignment} , {results2.task_assignment} , ")
    # print(f"here are the station loads {results1.loads} , {results2.loads} ,")


def test_vdls(salbp, C, t_times, precs):
    start = time.time()
    results = vdls_call(salbp, cycle_time=C, task_times_list=t_times, precedence_list=precs)
    assert sum(results.loads) == sum(t_times), 'Task times mismatched with loads'
    assert max(results.loads) <= C, 'Max load greater than cycle time'
    print(f"✅ Created ALBPSolution using vdls with {results.n_stations} stations in {time.time() - start} seconds")
    print("here are the station loads", results.loads)


def test_vdls_type2(salbp, t_times, precs):
    start = time.time()
    S = 4
    my_lb = salbp.calc_salbp_2_lbs(t_times, S)
    my_ub = salbp.calc_salbp_2_ub(t_times, S)
    results = vdls_type2_call(salbp, S=S, task_times_list=t_times, precedence_list=precs)
    assert sum(results.loads) == sum(t_times), 'Task times mismatched with loads'
    print(f"✅ Created ALBPSolution using vdls with {results.cycle_time} cycle time in {time.time() - start} "
          f"seconds. The lower bound is {my_lb}, upperbound is {my_ub}")
    print("here are the station loads", results.loads)
    print("Testing results to dict", results.to_dict())


# ===========================================================================
# Benchmark instance used by the regression tests
# ===========================================================================

def load_n50_instance():
    """50-task benchmark instance ('instance_n=50_210')."""
    alb_dict = {
        'num_tasks': 50, 'cycle_time': 1000,
        'task_times': {'1': 141, '2': 137, '3': 51, '4': 439, '5': 125, '6': 330, '7': 255, '8': 62, '9': 33,
                       '10': 490, '11': 58, '12': 91, '13': 115, '14': 211, '15': 392, '16': 158, '17': 537,
                       '18': 66, '19': 345, '20': 563, '21': 211, '22': 466, '23': 215, '24': 228, '25': 568,
                       '26': 477, '27': 88, '28': 41, '29': 482, '30': 92, '31': 136, '32': 174, '33': 523,
                       '34': 125, '35': 52, '36': 26, '37': 516, '38': 533, '39': 123, '40': 617, '41': 503,
                       '42': 263, '43': 528, '44': 106, '45': 172, '46': 110, '47': 39, '48': 108, '49': 76,
                       '50': 323},
        'precedence_relations': [['1', '4'], ['2', '5'], ['2', '8'], ['2', '9'], ['2', '10'], ['3', '6'],
                                 ['3', '7'], ['3', '9'], ['3', '11'], ['4', '12'], ['5', '13'], ['6', '14'],
                                 ['8', '16'], ['8', '18'], ['8', '28'], ['9', '15'], ['10', '17'], ['12', '20'],
                                 ['13', '21'], ['14', '19'], ['15', '22'], ['18', '23'], ['19', '24'],
                                 ['20', '28'], ['21', '26'], ['22', '25'], ['22', '27'], ['22', '33'],
                                 ['24', '31'], ['25', '32'], ['26', '29'], ['26', '30'], ['26', '33'],
                                 ['27', '34'], ['29', '35'], ['30', '36'], ['31', '39'], ['32', '37'],
                                 ['33', '38'], ['33', '40'], ['33', '41'], ['33', '44'], ['34', '42'],
                                 ['34', '43'], ['35', '48'], ['36', '48'], ['37', '45'], ['38', '46'],
                                 ['39', '48'], ['40', '47'], ['41', '49'], ['42', '50']],
        'instance': 'instance_n=50_210',
    }
    C = alb_dict['cycle_time']
    t_times = [val for _, val in alb_dict['task_times'].items()]
    precs = [[int(child), int(parent)] for child, parent in alb_dict['precedence_relations']]
    return C, t_times, precs


# ===========================================================================
# Runner: executes every test, isolating failures so one broken test
# doesn't prevent the rest of the suite from reporting results.
# ===========================================================================

def run_test(name, func):
    try:
        func()
        return True
    except Exception as e:
        print(f"❌ {name} failed: {e}")
        import traceback
        traceback.print_exc()
        return False


def main():
    salbp = import_salbp()
    if salbp is None:
        print("❌ Cannot run tests: SALBP1_heuristics module is not available")
        return

    C, t_times, precs = load_n50_instance()

    unit_tests = [
        ("solution_manipulation", lambda: test_solution_manipulation(salbp)),
        ("albp accessing and mutation", lambda :test_task_time_get_and_set(salbp)),
        ("lower_bounds", lambda: test_lower_bounds(salbp)),
        ("reverse_precedence_matrix", lambda: test_reverse_precedence_matrix(salbp, C, t_times, precs)),
        ("add_precedence_relation", lambda: test_add_precedence_relation(salbp)),
        ("deepcopy", lambda: test_deepcopy(salbp)),
        ("heads_and_tails", lambda: test_heads_and_tails(salbp, C, t_times, precs)),
        ("positional weight", lambda: test_get_positional_weight(salbp)),
        ("test reverse positional weight", lambda: test_get_reverse_positional_weight(salbp)),
        ("critical paths", lambda: test_get_critical_paths(salbp)),
        ("test_ranking_solution", lambda: test_ranking_solution(salbp)),
        ("path stats", lambda: test_get_path_stats(salbp)),
        ("incomperables ", lambda: test_list_incomperables(salbp, C, t_times, precs)),
        ("feature generation", lambda: test_feature_generation(salbp, C, t_times, precs))

    ]

    regression_tests = [
        ("ils", lambda: test_ils(salbp, C, t_times, precs)),
        ("tabu", lambda: test_tabu(salbp, C, t_times, precs)),
        ("priority_type1", lambda: test_priority_type1(salbp, C, t_times, precs)),
        ("priority_type1_timed", lambda: test_priority_type1_timed(salbp, C, t_times, precs)),
        ("priority_type2", lambda: test_priority_type2(salbp, t_times, precs)),
        ("hoff", lambda: test_hoff(salbp, C, t_times, precs)),
        ("mhh", lambda: test_mhh(salbp, C, t_times, precs)),
        ("alpha beta mhh", lambda: test_alpha_beta_mhh(salbp, C, t_times, precs)),
        ("gamma mhh", lambda: test_gamma_mhh(salbp, C, t_times, precs)),
        ("priority change mhh", lambda: test_priority_change_mhh(salbp, C, t_times, precs)),
        ("rep_mhh", lambda: test_rep_mhh(salbp, C, t_times, precs)),
        ("vdls", lambda: test_vdls(salbp, C, t_times, precs)),
        ("vdls_type2", lambda: test_vdls_type2(salbp, t_times, precs)),

    ]

    print("\n=== Unit tests ===")
    unit_results = [(name, run_test(name, func)) for name, func in unit_tests]

    print("\n=== Regression tests ===")
    regression_results = [(name, run_test(name, func)) for name, func in regression_tests]

    all_results = unit_results + regression_results
    passed = sum(1 for _, ok in all_results if ok)
    print(f"\n=== Summary: {passed}/{len(all_results)} tests passed ===")
    for name, ok in all_results:
        print(f"  {'✅' if ok else '❌'} {name}")


if __name__ == "__main__":
    main()