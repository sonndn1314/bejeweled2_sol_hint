#ifndef MOVE_H
#define MOVE_H
#include <cstdint>
#include <cmath>
#include "Board.hpp"

using namespace std;

//  Mỗi nước đi gồm 2 tọa độ kề nhau: (x1,y1) và (x2,y2).
//  Hàm toSolPos() mã hóa thành byte "hint arrow position" theo định dạng .sol của game.

struct Move {
    uint8_t x1 = 0, y1 = 0;  // Ô thứ nhất
    uint8_t x2 = 0, y2 = 0;  // Ô thứ hai (kề ô thứ nhất)

    Move() : x1(0), y1(0), x2(0), y2(0) {}
    Move(uint8_t ax1, uint8_t ay1, uint8_t ax2, uint8_t ay2)
        : x1(ax1), y1(ay1), x2(ax2), y2(ay2) {}

    /// Kiểm tra hai ô có kề nhau (Manhattan distance = 1)
    bool isAdjacent() const {
        int dx = abs(static_cast<int>(x1) - static_cast<int>(x2));
        int dy = abs(static_cast<int>(y1) - static_cast<int>(y2));
        return (dx + dy) == 1;
    }

    /// Mã hóa nước đi thành byte "hint arrow position" cho file .sol.
    uint8_t toSolPos(const Board& board) const {
        Cell c1 = board.getCell(x1, y1);
        Cell c2 = board.getCell(x2, y2);

        auto isDraggable = [](const Cell& c) {
            return !c.isEmpty() && !c.isRock();
        };

        bool d1 = isDraggable(c1);
        bool d2 = isDraggable(c2);

        bool startAtCell1 = true;
        if (d1 && !d2) {
            startAtCell1 = true;
        } else if (d2 && !d1) {
            startAtCell1 = false;
        } else {
            // Cả hai đều kéo được (hoặc cả hai không kéo được, nhưng trường hợp này swap không hợp lệ).
            // Mặc định:
            if (y1 == y2) {
                // Ưu tiên H-LEFT (nút kéo từ phải sang trái)
                startAtCell1 = (x1 > x2);
            } else {
                // Ưu tiên V-UP (nút kéo từ dưới lên trên)
                startAtCell1 = (y1 > y2);
            }
        }

        uint8_t srcX = startAtCell1 ? x1 : x2;
        uint8_t srcY = startAtCell1 ? y1 : y2;
        uint8_t dstX = startAtCell1 ? x2 : x1;
        uint8_t dstY = startAtCell1 ? y2 : y1;

        if (srcY == dstY) {
            // Ngang
            if (srcX > dstX) {
                // Kéo sang trái (H-LEFT): 0x00 - 0x3F
                return static_cast<uint8_t>(srcY * 8 + srcX);
            } else {
                // Kéo sang phải (H-RIGHT): 0x80 - 0xBF
                return static_cast<uint8_t>(0x80 + srcY * 8 + srcX);
            }
        } else {
            // Dọc
            if (srcY > dstY) {
                // Kéo lên trên (V-UP): 0x40 - 0x7F
                return static_cast<uint8_t>(0x40 + srcY * 8 + srcX);
            } else {
                // Kéo xuống dưới (V-DOWN): 0xC0 - 0xFF
                return static_cast<uint8_t>(0xC0 + srcY * 8 + srcX);
            }
        }
    }

    uint8_t toSolPos() const {
        if (y1 == y2) {
            uint8_t xRight = x1 > x2 ? x1 : x2;
            return static_cast<uint8_t>(y1 * 8 + xRight);
        }

        uint8_t yDown = y1 > y2 ? y1 : y2;
        return static_cast<uint8_t>(0x40 + yDown * 8 + x1);
    }
};

#endif