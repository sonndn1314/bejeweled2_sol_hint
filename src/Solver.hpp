#ifndef SOLVER_H
#define SOLVER_H
#include "Board.hpp"
#include "GameSimulator.hpp"
#include "Move.hpp"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <queue>
#include <unordered_set>
#include <vector>

using namespace std;

// ============================================================
//  Solver.hpp  v3  –  A* Search
// ============================================================
//  Heuristic:
//    h = countNonEmpty(board) + rocks * 2
//    → Ưu tiên board có ít gem/bomb hơn (gần giải xong hơn)
//    → Phạt thêm board nhiều đá (cần powered gem / hyper)
//
//  Tối ưu:
//    - Closed set toàn cục (không re-explore state đã duyệt)
//    - Priority queue theo f = g + h
//    - MAX_STATES = 5,000,000
// ============================================================

class Solver {
public:
    struct SolveResult {
        bool solved = false;
        vector<Move>  solutionMoves;
        vector<Board> solutionBoards;
        int statesExplored = 0;
    };

    SolveResult solve(const Board& startBoard) const {
        SolveResult result;

        if (startBoard.isSolved()) {
            result.solved = true;
            result.solutionBoards.push_back(startBoard);
            cerr << "[Solver] Board da giai san!\n";
            return result;
        }

        // Node cho A*
        struct Node {
            Board board;
            vector<Move>  moves;
            vector<Board> boards;
            int g;   // số nước đã đi
            int h;   // heuristic
            int f() const { return g + h; }
            // Min-heap: node có f nhỏ hơn được ưu tiên
            bool operator>(const Node& o) const { return f() > o.f(); }
        };

        priority_queue<Node, vector<Node>, greater<Node>> openSet;
        unordered_set<uint64_t> closedSet;
        closedSet.reserve(500000);

        int h0 = heuristic(startBoard);
        Node start;
        start.board = startBoard;
        start.boards.push_back(startBoard);
        start.g = 0;
        start.h = h0;
        openSet.push(start);
        closedSet.insert(hashBoard(startBoard));

        int statesExplored = 0;
        GameSimulator sim;

        while (!openSet.empty() && statesExplored < MAX_STATES) {
            Node curr = openSet.top(); openSet.pop();
            ++statesExplored;

            auto legalMoves = sim.generateAllLegalMoves(curr.board);

            for (auto& m : legalMoves) {
                auto nextOpt = sim.applyMove(curr.board, m);
                if (!nextOpt) continue;

                // Tìm thấy lời giải
                if (nextOpt->isSolved()) {
                    result.solved        = true;
                    result.solutionMoves  = curr.moves;
                    result.solutionMoves.push_back(m);
                    result.solutionBoards = curr.boards;
                    result.solutionBoards.push_back(*nextOpt);
                    result.statesExplored = statesExplored;
                    cerr << "[Solver] Tim thay loi giai voi "
                              << result.solutionMoves.size()
                              << " nuoc di! Da duyet "
                              << statesExplored << " trang thai.\n";
                    return result;
                }

                uint64_t h = hashBoard(*nextOpt);
                if (closedSet.count(h)) continue;
                closedSet.insert(h);

                Node next;
                next.board  = *nextOpt;
                next.moves  = curr.moves;  next.moves.push_back(m);
                next.boards = curr.boards; next.boards.push_back(*nextOpt);
                next.g = curr.g + 1;
                next.h = heuristic(*nextOpt);
                openSet.push(move(next));
            }
        }

        result.statesExplored = statesExplored;
        result.solutionBoards.push_back(startBoard);
        cerr << "[Solver] Khong tim thay loi giai! Da duyet "
                  << statesExplored << " trang thai.\n";
        return result;
    }

private:
    static constexpr int MAX_STATES = 5000000;

    // Heuristic A*: gems còn lại + phạt đá
    static int heuristic(const Board& b) {
        int gems  = b.countNonEmpty();
        int rocks = GameSimulator::countRocks(b);
        // Mỗi move clear được ít nhất 3 gem → h ít nhất là ceil(gems/max_clear)
        // Dùng h = gems + rocks*2: đá cần powered gem hoặc hyper để phá → khó hơn
        return gems + rocks * 2;
    }

    static uint64_t hashBoard(const Board& b) {
        uint64_t h = 14695981039346656037ULL;
        for (const Cell& c : b.rawData()) {
            h ^= static_cast<uint8_t>(c.kind); h *= 1099511628211ULL;
            h ^= c.color;                       h *= 1099511628211ULL;
            h ^= c.meta;                        h *= 1099511628211ULL;
        }
        return h;
    }
};

#endif