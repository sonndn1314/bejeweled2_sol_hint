#ifndef GAMESIMULATOR_H
#define GAMESIMULATOR_H
#include "Board.hpp"
#include "Move.hpp"
#include "Optional.hpp"
#include <array>
#include <deque>
#include <utility>
#include <vector>
#include <cstdlib>

using namespace std;

class GameSimulator {
public:
    // Helper to check if a cell is part of a match 3+
    static bool isCellInMatch3(const Board& board, int cx, int cy) {
        Cell c = board.getCell(cx, cy);
        if (!c.isMatchable()) return false;

        // Check horizontal
        int l = cx, r = cx;
        while (l > 0 && board.getCell(l - 1, cy).isMatchable() && board.getCell(l - 1, cy).color == c.color) {
            --l;
        }
        while (r < Board::WIDTH - 1 && board.getCell(r + 1, cy).isMatchable() && board.getCell(r + 1, cy).color == c.color) {
            ++r;
        }
        if (r - l + 1 >= 3) return true;

        // Check vertical
        int t = cy, b = cy;
        while (t > 0 && board.getCell(cx, t - 1).isMatchable() && board.getCell(cx, t - 1).color == c.color) {
            --t;
        }
        while (b < Board::HEIGHT - 1 && board.getCell(cx, b + 1).isMatchable() && board.getCell(cx, b + 1).color == c.color) {
            ++b;
        }
        if (b - t + 1 >= 3) return true;

        return false;
    }

    // Helper to check if a swap is valid
    static bool isValidSwap(const Board& board, const Move& move) {
        if (!move.isAdjacent()) return false;

        Cell c1 = board.getCell(move.x1, move.y1);
        Cell c2 = board.getCell(move.x2, move.y2);

        // swap cấm: rock + trống; bomb + trống; rock + bomb.
        if ((c1.isRock() && c2.isEmpty()) || (c2.isRock() && c1.isEmpty())) return false;
        if ((c1.isBomb() && c2.isEmpty()) || (c2.isBomb() && c1.isEmpty())) return false;
        if ((c1.isRock() && c2.isBomb()) || (c2.isRock() && c1.isBomb())) return false;

        // Empty + Empty is also not allowed
        if (c1.isEmpty() && c2.isEmpty()) return false;

        // Rock + Rock is also not allowed
        if (c1.isRock() && c2.isRock()) return false;

        // hyper + gem; hyper + bomb; hyper + rock; hyper + hyper: luôn hợp lệ
        if (c1.isHyper() && (c2.isGem() || c2.isBomb() || c2.isRock() || c2.isHyper())) return true;
        if (c2.isHyper() && (c1.isGem() || c1.isBomb() || c1.isRock() || c1.isHyper())) return true;

        // Swap 2 ô với nhau xong sau thì 1 trong 2 ô đó phải trong match 3+ hoặc cả 2 đều trong match3+
        Board temp = board;
        temp.swapCells(move.x1, move.y1, move.x2, move.y2);

        return isCellInMatch3(temp, move.x1, move.y1) || isCellInMatch3(temp, move.x2, move.y2);
    }

    // applyMove
    Optional<Board> applyMove(const Board& input, const Move& move) const {
        if (!isValidSwap(input, move)) {
            return Optional<Board>();
        }

        Board board = input;
        Cell c1 = board.getCell(move.x1, move.y1);
        Cell c2 = board.getCell(move.x2, move.y2);
        bool swapIntoEmpty = c1.isEmpty() || c2.isEmpty();

        board.swapCells(move.x1, move.y1, move.x2, move.y2);

        vector<pair<int, int>> initialExplosions;
        vector<pair<int, int>> creationHints;

        bool hasHyper = c1.isHyper() || c2.isHyper();
        if (hasHyper) {
            if (c1.isHyper() && c2.isHyper()) {
                // Clear all hyper cubes
                for (int y = 0; y < Board::HEIGHT; ++y) {
                    for (int x = 0; x < Board::WIDTH; ++x) {
                        if (board.getCell(x, y).isHyper()) {
                            board.setCell(x, y, Cell::empty());
                        }
                    }
                }
            } else if ((c1.isHyper() && c2.isRock()) || (c2.isHyper() && c1.isRock())) {
                // Clear the swapped hyper cube and all rocks
                board.setCell(move.x1, move.y1, Cell::empty());
                board.setCell(move.x2, move.y2, Cell::empty());
                for (int y = 0; y < Board::HEIGHT; ++y) {
                    for (int x = 0; x < Board::WIDTH; ++x) {
                        if (board.getCell(x, y).isRock()) {
                            board.setCell(x, y, Cell::empty());
                        }
                    }
                }
            } else if ((c1.isHyper() && c2.isBomb()) || (c2.isHyper() && c1.isBomb())) {
                // Clear the swapped hyper cube and all bombs (no explosion)
                board.setCell(move.x1, move.y1, Cell::empty());
                board.setCell(move.x2, move.y2, Cell::empty());
                for (int y = 0; y < Board::HEIGHT; ++y) {
                    for (int x = 0; x < Board::WIDTH; ++x) {
                        if (board.getCell(x, y).isBomb()) {
                            board.setCell(x, y, Cell::empty());
                        }
                    }
                }
            } else {
                // Hyper + Gem
                uint8_t targetColor = c1.isHyper() ? c2.color : c1.color;
                int hx = c1.isHyper() ? move.x2 : move.x1;
                int hy = c1.isHyper() ? move.y2 : move.y1;
                board.setCell(hx, hy, Cell::empty());

                for (int y = 0; y < Board::HEIGHT; ++y) {
                    for (int x = 0; x < Board::WIDTH; ++x) {
                        Cell c = board.getCell(x, y);
                        if (c.isMatchable() && c.color == targetColor) {
                            if (c.isPowered()) {
                                initialExplosions.push_back({x, y});
                            }
                            board.setCell(x, y, Cell::empty());
                        }
                    }
                }
            }
            applyGravity(board);
        } else {
            creationHints = { { (int)move.x1, (int)move.y1 }, { (int)move.x2, (int)move.y2 } };
        }

        cascadeBoard(board, creationHints, initialExplosions, swapIntoEmpty);
        return board;
    }

    // generateAllLegalMoves
    vector<Move> generateAllLegalMoves(const Board& input) const {
        vector<Move> moves;
        moves.reserve(3 * Board::NUM_CELLS);

        for (int y = 0; y < Board::HEIGHT; ++y) {
            for (int x = 0; x < Board::WIDTH; ++x) {
                Cell c = input.getCell(x, y);
                if (c.isEmpty()) continue;

                auto tryNeighbor = [&](int nx, int ny) {
                    if (nx < 0 || nx >= Board::WIDTH || ny < 0 || ny >= Board::HEIGHT) return;
                    Move m{uint8_t(x), uint8_t(y), uint8_t(nx), uint8_t(ny)};
                    if (isValidSwap(input, m)) {
                        moves.push_back(m);
                    }
                };

                tryNeighbor(x + 1, y);
                tryNeighbor(x - 1, y);
                tryNeighbor(x, y + 1);
                tryNeighbor(x, y - 1);
            }
        }
        return moves;
    }

    static int countRocks(const Board& b) {
        int n = 0;
        for (const Cell& c : b.rawData()) if (c.isRock()) ++n;
        return n;
    }

    // Cascade board ban đầu (gọi trước khi solve)
    static void resolveBoard(Board& board) {
        vector<pair<int, int>> initialExplosions;
        for (int y = 0; y < Board::HEIGHT; ++y) {
            for (int x = 0; x < Board::WIDTH; ++x) {
                Cell c = board.getCell(x, y);
                if (c.isBomb() && c.meta == 0) {
                    initialExplosions.push_back({x, y});
                }
            }
        }
        cascadeBoard(board, vector<pair<int, int>>(), initialExplosions, false, false);
    }

private:
    static bool hasSuspendedBlocks(const Board& board) {
        for (int x = 0; x < Board::WIDTH; ++x) {
            bool foundEmpty = false;
            for (int y = Board::HEIGHT - 1; y >= 0; --y) {
                Cell c = board.getCell(x, y);
                if (c.isEmpty()) {
                    foundEmpty = true;
                } else if (foundEmpty) {
                    return true;
                }
            }
        }
        return false;
    }

    static void applyGravity(Board& board) {
        for (int x = 0; x < Board::WIDTH; ++x) {
            vector<Cell> col;
            col.reserve(Board::HEIGHT);
            for (int y = 0; y < Board::HEIGHT; ++y) {
                Cell c = board.getCell(x, y);
                if (!c.isEmpty()) col.push_back(c);
            }
            int wy = Board::HEIGHT - 1;
            for (int i = (int)col.size() - 1; i >= 0; --i)
                board.setCell(x, wy--, col[i]);
            while (wy >= 0) board.setCell(x, wy--, Cell::empty());
        }
    }

    struct MatchRun { int startX, startY, length; bool horizontal; uint8_t color; };

    static vector<MatchRun> findAllMatchRuns(const Board& board) {
        vector<MatchRun> runs;
        for (int y = 0; y < Board::HEIGHT; ++y) {
            int x = 0;
            while (x < Board::WIDTH) {
                Cell c = board.getCell(x, y);
                if (!c.isMatchable()) { ++x; continue; }
                int end = x + 1;
                while (end < Board::WIDTH && board.getCell(end, y).isMatchable()
                       && board.getCell(end, y).color == c.color) ++end;
                if (end - x >= 3) runs.push_back({x, y, end - x, true, c.color});
                x = end;
            }
        }
        for (int x = 0; x < Board::WIDTH; ++x) {
            int y = 0;
            while (y < Board::HEIGHT) {
                Cell c = board.getCell(x, y);
                if (!c.isMatchable()) { ++y; continue; }
                int end = y + 1;
                while (end < Board::HEIGHT && board.getCell(x, end).isMatchable()
                       && board.getCell(x, end).color == c.color) ++end;
                if (end - y >= 3) runs.push_back({x, y, end - y, false, c.color});
                y = end;
            }
        }
        return runs;
    }

    static array<bool, Board::NUM_CELLS> buildMatchMask(const vector<MatchRun>& runs) {
        array<bool, Board::NUM_CELLS> mask{}; mask.fill(false);
        for (auto& r : runs)
            for (int i = 0; i < r.length; ++i)
                mask[Board::cellIndex(r.horizontal ? r.startX + i : r.startX,
                                      r.horizontal ? r.startY   : r.startY + i)] = true;
        return mask;
    }

    static bool boardHasAnyMatch(const Board& b) { return !findAllMatchRuns(b).empty(); }

    static void triggerExplosions(Board& board, const vector<pair<int, int>>& initialExplosions) {
        deque<pair<int, int>> queue;
        array<bool, Board::NUM_CELLS> queued{};
        queued.fill(false);

        for (auto& pos : initialExplosions) {
            int idx = Board::cellIndex(pos.first, pos.second);
            if (!queued[idx]) {
                queued[idx] = true;
                queue.push_back(pos);
            }
        }

        while (!queue.empty()) {
            auto pos = queue.front();
            queue.pop_front();

            int cx = pos.first;
            int cy = pos.second;

            board.setCell(cx, cy, Cell::empty());

            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    int nx = cx + dx;
                    int ny = cy + dy;
                    if (nx < 0 || nx >= Board::WIDTH || ny < 0 || ny >= Board::HEIGHT) continue;

                    Cell nc = board.getCell(nx, ny);
                    if (nc.isEmpty()) continue;

                    int nidx = Board::cellIndex(nx, ny);
                    if (nc.isBomb() || nc.isPowered()) {
                        if (!queued[nidx]) {
                            queued[nidx] = true;
                            queue.push_back({nx, ny});
                        }
                    } else {
                        board.setCell(nx, ny, Cell::empty());
                    }
                }
            }
        }
    }

    static void processMatchCreations(Board& board,
                                       const vector<MatchRun>& runs,
                                       const array<bool, Board::NUM_CELLS>& matchMask,
                                       vector<pair<int, int>>& pendingExplosions,
                                       array<bool, Board::NUM_CELLS>& cleared,
                                       const vector<pair<int, int>>& creationHints,
                                       const array<bool, Board::WIDTH>& columnHadFallingGems) {
        array<int, Board::NUM_CELLS> keepScore{}; keepScore.fill(-1);
        array<int, Board::NUM_CELLS> maxRL{};     maxRL.fill(0);
        for (auto& run : runs) {
            if (run.length < 4) continue;
            int bestIdx = -1;

            // Check if any player swap coordinate aligns with the matched run's columns/rows
            bool swapIsHorizontal = false;
            bool swapIsVertical = false;
            if (creationHints.size() == 2) {
                if (creationHints[0].second == creationHints[1].second) swapIsHorizontal = true;
                if (creationHints[0].first == creationHints[1].first) swapIsVertical = true;
            }

            for (auto& hint : creationHints) {
                int hintX = hint.first;
                int hintY = hint.second;
                if (run.horizontal) {
                    bool exactMatch = (hintY == run.startY && hintX >= run.startX && hintX < run.startX + run.length);
                    bool intersectionMatch = (swapIsVertical && hintX >= run.startX && hintX < run.startX + run.length);
                    if (exactMatch || intersectionMatch) {
                        bestIdx = Board::cellIndex(hintX, run.startY);
                        break;
                    }
                } else {
                    bool exactMatch = (hintX == run.startX && hintY >= run.startY && hintY < run.startY + run.length);
                    bool intersectionMatch = (swapIsHorizontal && hintY >= run.startY && hintY < run.startY + run.length);
                    if (exactMatch || intersectionMatch) {
                        bestIdx = Board::cellIndex(run.startX, hintY);
                        break;
                    }
                }
            }

            if (bestIdx < 0) {
                if (run.length >= 5) {
                    // Hypercube (Match 5): always place at the center of the run
                    int centerOffset = (run.length - 1) / 2;
                    int cx = run.horizontal ? run.startX + centerOffset : run.startX;
                    int cy = run.horizontal ? run.startY : run.startY + centerOffset;
                    bestIdx = Board::cellIndex(cx, cy);
                } else {
                    // Power Gem (Match 4): place at leftmost (horizontal) or lowest (vertical) candidate
                    vector<pair<int, int>> candidates;
                    for (int i = 0; i < run.length; ++i) {
                        int x = run.horizontal ? run.startX + i : run.startX;
                        int y = run.horizontal ? run.startY : run.startY + i;
                        if (columnHadFallingGems[x]) {
                            candidates.push_back({x, y});
                        }
                    }

                    pair<int, int> chosenCell;
                    bool foundCandidate = false;

                    if (!candidates.empty()) {
                        if (run.horizontal) {
                            chosenCell = candidates.front();
                            foundCandidate = true;
                        } else {
                            chosenCell = candidates.back();
                            foundCandidate = true;
                        }
                    }

                    if (!foundCandidate) {
                        int centerOffset = (run.length - 1) / 2;
                        int x = run.horizontal ? run.startX + centerOffset : run.startX;
                        int y = run.horizontal ? run.startY : run.startY + centerOffset;
                        bestIdx = Board::cellIndex(x, y);
                    } else {
                        bestIdx = Board::cellIndex(chosenCell.first, chosenCell.second);
                    }
                }
            }

            if (bestIdx >= 0 && run.length > maxRL[bestIdx]) {
                maxRL[bestIdx] = run.length; keepScore[bestIdx] = run.length;
            }
        }

        array<int, Board::NUM_CELLS> horizCount{}; horizCount.fill(0);
        array<int, Board::NUM_CELLS> vertCount{}; vertCount.fill(0);
        for (auto& run : runs) {
            for (int i = 0; i < run.length; ++i) {
                int x = run.horizontal ? run.startX + i : run.startX;
                int y = run.horizontal ? run.startY : run.startY + i;
                int idx = Board::cellIndex(x, y);
                if (run.horizontal) horizCount[idx]++;
                else vertCount[idx]++;
            }
        }

        for (int idx = 0; idx < Board::NUM_CELLS; ++idx) {
            if (horizCount[idx] > 0 && vertCount[idx] > 0) {
                if (keepScore[idx] < 4) {
                    keepScore[idx] = 4;
                }
            }
        }

        array<bool, Board::NUM_CELLS> wasPowered{}; wasPowered.fill(false);
        for (int y = 0; y < Board::HEIGHT; ++y)
            for (int x = 0; x < Board::WIDTH; ++x) {
                int idx = Board::cellIndex(x, y);
                if (matchMask[idx] && board.getCell(x, y).isPowered())
                    wasPowered[idx] = true;
            }

        for (int y = 0; y < Board::HEIGHT; ++y)
            for (int x = 0; x < Board::WIDTH; ++x) {
                int idx = Board::cellIndex(x, y);
                if (keepScore[idx] < 4) continue;
                uint8_t color = board.getCell(x, y).color;
                if (keepScore[idx] >= 5) board.setCell(x, y, Cell::hyper());
                else                   board.setCell(x, y, Cell::gem(color, true));
            }

        for (int y = 0; y < Board::HEIGHT; ++y)
            for (int x = 0; x < Board::WIDTH; ++x) {
                int idx = Board::cellIndex(x, y);
                if (!matchMask[idx] || keepScore[idx] >= 4) continue;
                board.setCell(x, y, Cell::empty());
                cleared[idx] = true;
            }

        for (int y = 0; y < Board::HEIGHT; ++y)
            for (int x = 0; x < Board::WIDTH; ++x)
                if (wasPowered[Board::cellIndex(x, y)])
                    pendingExplosions.push_back({x, y});
    }

    static void cascadeBoard(Board& board,
                             const vector<pair<int, int>>& creationHints,
                             vector<pair<int, int>>& initialExplosions,
                             bool swapIntoEmpty = false,
                             bool isPlayerMove = true) {
        bool debug = (getenv("DEBUG_SIM") != nullptr);
        vector<pair<int, int>> pendingExplosions = initialExplosions;
        bool decrementedBombs = false;

        if (debug) {
            cout << "[DEBUG_SIM] Starting cascadeBoard. Initial board:\n";
            board.print(cout);
        }

        if (!pendingExplosions.empty()) {
            if (debug) cout << "[DEBUG_SIM] Triggering initial explosions\n";
            triggerExplosions(board, pendingExplosions);
            pendingExplosions.clear();
            if (debug) {
                cout << "[DEBUG_SIM] Board after initial explosions:\n";
                board.print(cout);
            }
        }

        while (true) {
            // --- Vòng lặp tìm match (1) ---
            bool isFirstIteration = true;
            while (true) {
                array<bool, Board::WIDTH> columnHadFallingGems{};
                columnHadFallingGems.fill(false);

                if (hasSuspendedBlocks(board)) {
                    bool shouldApplyGravity = true;
                    if (isFirstIteration && swapIntoEmpty) {
                        auto runs = findAllMatchRuns(board);
                        if (!runs.empty()) {
                            shouldApplyGravity = false;
                        }
                    }
                    if (shouldApplyGravity) {
                        for (int x = 0; x < Board::WIDTH; ++x) {
                            bool foundEmpty = false;
                            for (int y = Board::HEIGHT - 1; y >= 0; --y) {
                                if (board.getCell(x, y).isEmpty()) {
                                    foundEmpty = true;
                                } else if (foundEmpty) {
                                    columnHadFallingGems[x] = true;
                                    break;
                                }
                            }
                        }

                        if (debug) cout << "[DEBUG_SIM] Applying gravity\n";
                        applyGravity(board);
                        if (debug) board.print(cout);
                    }
                }
                isFirstIteration = false;

                auto runs = findAllMatchRuns(board);
                if (!runs.empty()) {
                    if (debug) {
                        cout << "[DEBUG_SIM] Found " << runs.size() << " match runs:\n";
                        for (auto& r : runs) {
                            cout << "  - " << (r.horizontal ? "H" : "V") << " run at (" << r.startX << "," << r.startY << ") length " << r.length << " color " << (int)r.color << "\n";
                        }
                    }
                    auto matchMask = buildMatchMask(runs);
                    array<bool, Board::NUM_CELLS> cleared{};
                    cleared.fill(false);

                    processMatchCreations(board, runs, matchMask, pendingExplosions, cleared, creationHints, columnHadFallingGems);
                    if (debug) {
                        cout << "[DEBUG_SIM] Board after processing match creations:\n";
                        board.print(cout);
                    }
                }

                if (!pendingExplosions.empty()) {
                    if (debug) cout << "[DEBUG_SIM] Triggering pending explosions\n";
                    triggerExplosions(board, pendingExplosions);
                    pendingExplosions.clear();
                    if (debug) {
                        cout << "[DEBUG_SIM] Board after pending explosions:\n";
                        board.print(cout);
                    }
                }

                if (hasSuspendedBlocks(board)) {
                    continue;
                }

                if (!findAllMatchRuns(board).empty()) {
                    continue;
                }

                break;
            }

            // --- -1 bomb count down cho toàn bộ bomb trong bảng (nếu có bomb) ---
            bool hasBombs = false;
            vector<pair<int, int>> explodingBombs;
            for (int y = 0; y < Board::HEIGHT; ++y) {
                for (int x = 0; x < Board::WIDTH; ++x) {
                    Cell c = board.getCell(x, y);
                    if (c.isBomb()) {
                        hasBombs = true;
                        if (c.meta == 0) {
                            explodingBombs.push_back({x, y});
                        } else if (c.meta != 0x80 && isPlayerMove && !decrementedBombs) {
                            c.meta--;
                            if (c.meta == 0) {
                                c.meta = 0x80;
                            }
                            board.setCell(x, y, c);
                        }
                    }
                }
            }
            if (isPlayerMove) {
                decrementedBombs = true;
            }

            if (hasBombs) {
                if (!explodingBombs.empty()) {
                    for (auto& pos : explodingBombs) {
                        pendingExplosions.push_back(pos);
                    }

                    triggerExplosions(board, pendingExplosions);
                    pendingExplosions.clear();

                    if (hasSuspendedBlocks(board) || !findAllMatchRuns(board).empty()) {
                        continue; // lặp lại từ bước tìm match (1)
                    }
                }
            }

            // Khôi phục các bomb vừa về 0 (0x80 -> 0)
            for (int y = 0; y < Board::HEIGHT; ++y) {
                for (int x = 0; x < Board::WIDTH; ++x) {
                    Cell c = board.getCell(x, y);
                    if (c.isBomb() && c.meta == 0x80) {
                        c.meta = 0;
                        board.setCell(x, y, c);
                    }
                }
            }

            break;
        }
    }
};

#endif