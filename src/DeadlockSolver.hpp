#ifndef DEADLOCK_SOLVER_H
#define DEADLOCK_SOLVER_H

#include "Board.hpp"
#include "GameSimulator.hpp"
#include "Move.hpp"
#include <queue>
#include <unordered_set>
#include <vector>
#include <iostream>
#include <cstdint>

using namespace std;

class DeadlockSolver {
public:
    struct Result {
        bool found = false;
        vector<Move> solutionMoves;
        vector<Board> solutionBoards;
        int statesExplored = 0;
    };

    /// Tìm đường đi từ startBoard đến một trạng thái không còn nước đi hợp lệ nào nữa.
    /// Sử dụng BFS để tìm đường đi ngắn nhất đến trạng thái deadlock.
    Result solve(const Board& startBoard, int maxStates = 500000) const {
        Result result;
        GameSimulator sim;

        // Nếu bảng ban đầu đã không còn nước đi hợp lệ nào
        if (sim.generateAllLegalMoves(startBoard).empty()) {
            result.found = true;
            result.solutionBoards.push_back(startBoard);
            cerr << "[DeadlockSolver] Board ban dau da khong con nuoc di hop le!\n";
            return result;
        }

        struct Node {
            Board board;
            vector<Move> moves;
            vector<Board> boards;
        };

        queue<Node> openSet;
        unordered_set<uint64_t> closedSet;
        closedSet.reserve(100000);

        // Push trạng thái bắt đầu
        Node start;
        start.board = startBoard;
        start.boards.push_back(startBoard);
        openSet.push(start);
        closedSet.insert(hashBoard(startBoard));

        int statesExplored = 0;

        while (!openSet.empty() && statesExplored < maxStates) {
            Node curr = openSet.front();
            openSet.pop();
            ++statesExplored;

            // Lấy tất cả nước đi hợp lệ từ trạng thái hiện tại
            auto legalMoves = sim.generateAllLegalMoves(curr.board);

            for (const auto& m : legalMoves) {
                auto nextOpt = sim.applyMove(curr.board, m);
                if (!nextOpt) continue;

                // Kiểm tra xem trạng thái mới có còn nước đi hợp lệ nào không
                auto nextLegalMoves = sim.generateAllLegalMoves(*nextOpt);
                if (nextLegalMoves.empty()) {
                    // Đã tìm thấy trạng thái deadlock!
                    result.found = true;
                    result.solutionMoves = curr.moves;
                    result.solutionMoves.push_back(m);
                    result.solutionBoards = curr.boards;
                    result.solutionBoards.push_back(*nextOpt);
                    result.statesExplored = statesExplored;
                    cerr << "[DeadlockSolver] Tim thay loi giai deadlock voi "
                         << result.solutionMoves.size()
                         << " nuoc di! Da duyet "
                         << statesExplored << " trang thai.\n";
                    return result;
                }

                // Tránh lặp trạng thái
                uint64_t h = hashBoard(*nextOpt);
                if (closedSet.count(h)) continue;
                closedSet.insert(h);

                Node next;
                next.board = *nextOpt;
                next.moves = curr.moves;
                next.moves.push_back(m);
                next.boards = curr.boards;
                next.boards.push_back(*nextOpt);

                openSet.push(move(next));
            }
        }

        result.statesExplored = statesExplored;
        result.solutionBoards.push_back(startBoard);
        cerr << "[DeadlockSolver] Khong tim thay trang thai deadlock! Da duyet "
             << statesExplored << " trang thai.\n";
        return result;
    }

private:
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

#endif // DEADLOCK_SOLVER_H
