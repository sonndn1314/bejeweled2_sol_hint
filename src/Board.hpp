#ifndef BOARD_H
#define BOARD_H
#include "Cell.hpp"
#include <array>
#include <iostream>
#include <utility>

using namespace std;

// Hệ tọa độ:
// x = cột (0..7, trái→phải)
// y = hàng (0..7, trên→dưới)

class Board {
public:
    static const int WIDTH = 8;
    static const int HEIGHT = 8;
    static const int NUM_CELLS = WIDTH * HEIGHT;

    // Khởi tạo bảng trống
    Board() { cells.fill(Cell::empty()); }

    // Truy xuất ô theo tọa độ (x, y)
    Cell getCell(int x, int y) const {
        return cells[cellIndex(x, y)];
    }

    // Gán ô theo tọa độ (x, y)
    void setCell(int x, int y, Cell c) {
        cells[cellIndex(x, y)] = c;
    }

    // Hoán đổi hai ô kề nhau
    void swapCells(int x1, int y1, int x2, int y2) {
        swap(cells[cellIndex(x1, y1)], cells[cellIndex(x2, y2)]);
    }

    // Kiểm tra bảng đã giải xong: TOÀN BỘ ô phải là ô trống
    bool isSolved() const {
        for (const Cell& c : cells)
            if (c.kind != Cell::Kind::Empty) return false;
        return true;
    }

    // Đếm tất cả ô không trống (kể cả Rock) — dùng cho heuristic
    int countNonEmpty() const {
        int count = 0;
        for (const Cell& c : cells)
            if (c.kind != Cell::Kind::Empty) ++count;
        return count;
    }

    // Tính chỉ số 1D từ tọa độ 2D
    static int cellIndex(int x, int y) { return y * WIDTH + x; }

    // Truy cập mảng ô thô (dùng cho hashing và so sánh)
    const array<Cell, NUM_CELLS>& rawData() const { return cells; }

    // In bảng ra console (debug)
    void print(ostream& os = cout) const {
        os << "  0  1  2  3  4  5  6  7\n";
        for (int y = 0; y < HEIGHT; ++y) {
            os << y << " ";
            for (int x = 0; x < WIDTH; ++x) {
                os << getCell(x, y).toString() << " ";
            }
            os << "\n";
        }
    }

    // So sánh hai Board (dùng cho unit test hoặc hash)
    bool operator==(const Board& other) const { return cells == other.cells; }
    bool operator!=(const Board& other) const { return cells != other.cells; }

private:
    // Mảng 64 ô, lưu trực tiếp kiểu Cell (3 byte/ô)
    array<Cell, NUM_CELLS> cells{};
};

#endif