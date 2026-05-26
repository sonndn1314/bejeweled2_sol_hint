#ifndef CELL_H
#define CELL_H
#include <cstdint>
#include <string>
using namespace std;

//  Mỗi ô có 3 thuộc tính:
//    - kind  : Loại vật thể (Trống, Ngọc, Đá, Bom, Hyper)
//    - color : Mã màu ngọc (0-6 thông thường). Bom dùng bombId làm color.
//    - meta  : Thông tin phụ. Ngọc: bit 0 = powered. Bom: bộ đếm ngược.

struct Cell {
    // Các loại vật thể trên bảng
    enum class Kind : uint8_t {
        Empty = 0,   // Ô trống
        Gem   = 1,   // Ngọc thường (có thể powered)
        Rock  = 2,   // Đá (không di chuyển được, chỉ phá bằng nổ kề)
        Bomb  = 3,   // Bom (có bộ đếm ngược, nổ khi = 0)
        Hyper = 4    // Hyper Cube (hoán đổi = xóa tất cả ngọc cùng màu)
    };

    Kind kind = Kind::Empty;
    uint8_t color = 0;   // Mã màu (Gem/Bomb). Hyper và Rock không dùng.
    uint8_t meta  = 0;   // Gem: bit0 = powered. Bomb: countdown timer.

    Cell() : kind(Kind::Empty), color(0), meta(0) {}
    Cell(Kind kindValue, uint8_t colorValue, uint8_t metaValue)
        : kind(kindValue), color(colorValue), meta(metaValue) {}

    static Cell empty() {
        return Cell(Kind::Empty, 0, 0);
    }
    static Cell gem(uint8_t color, bool powered) {
        return Cell(Kind::Gem, color, uint8_t(powered ? 1 : 0));
    }
    static Cell rock() {
        return Cell(Kind::Rock, 0, 0);
    }
    static Cell bomb(uint8_t color, uint8_t timer) {
        return Cell(Kind::Bomb, color, timer);
    }
    static Cell hyper() {
        return Cell(Kind::Hyper, 0, 0);
    }

    // Truy vấn thuộc tính
    bool isEmpty() const {
        return kind == Kind::Empty;
    }
    bool isRock() const {
        return kind == Kind::Rock;
    }
    bool isBomb() const {
        return kind == Kind::Bomb;
    }
    bool isHyper() const {
        return kind == Kind::Hyper;
    }
    bool isGem() const {
        return kind == Kind::Gem;
    }
    bool isPowered() const {
        return isGem() && (meta & 0x01);
    }

    // Ô có thể di chuyển được?
    bool isMovable() const {
        return kind == Kind::Gem || kind == Kind::Bomb ||
               kind == Kind::Hyper || kind == Kind::Rock;
    }

    // Ô có thể tham gia match 3?
    bool isMatchable() const {
        return kind == Kind::Gem;
    }

    // So sánh (cần cho Board::operator==)
    bool operator==(const Cell& o) const {
        return kind == o.kind && color == o.color && meta == o.meta;
    }
    bool operator!=(const Cell& o) const { return !(*this == o); }

    // Hiển thị debug
    string toString() const {
        switch (kind) {
            case Kind::Empty: return "..";
            case Kind::Gem:   return string(1, "YWBRGOP"[color % 7]) + (isPowered() ? "*" : " ");
            case Kind::Rock:  return "##";
            case Kind::Bomb:  return "B" + to_string(meta);
            case Kind::Hyper: return "H!";
            default:          return "??";
        }
    }
};

#endif