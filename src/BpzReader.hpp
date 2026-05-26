#ifndef BPZREADER_H
#define BPZREADER_H
#include "Board.hpp"
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;


class BpzReader {
public:
    // Kết quả đọc file: dữ liệu thô (để copy header) + bảng đã parse
    struct ParseResult {
        vector<uint8_t> rawBytes;   // Toàn bộ byte gốc
        Board board;                     // Bảng 8×8 đã parse
    };

    // Đọc một file .bpz và trả về Board tương ứng.
    ParseResult read(const string& filePath) const {
        auto bytes = readBinaryFile(filePath);
        if (bytes.size() < 16)
            throw runtime_error("File .bpz qua nho: " + filePath);

        // Tìm marker "Solution" để xác định vị trí bắt đầu dữ liệu bảng
        size_t markerPos = findAsciiMarker(bytes, "Solution");
        if (markerPos == string::npos)
            throw runtime_error("Khong tim thay marker 'Solution' trong: " + filePath);

        size_t boardStart = markerPos + 8;  // "Solution" dài 8 ký tự

        // Xác định mapping Rock/Bomb
        pair<uint8_t, uint8_t> mapping = detectRockBombMapping(bytes, boardStart);
        uint8_t rockId = mapping.first;
        uint8_t bombId = mapping.second;

        // Đọc tuần tự 64 ô
        Board board;
        size_t offset = boardStart;

        for (int i = 0; i < Board::NUM_CELLS; ++i) {
            if (offset >= bytes.size())
                throw runtime_error("Du lieu board bi cat ngan trong: " + filePath);

            int x = i % Board::WIDTH;
            int y = i / Board::WIDTH;

            // Ô trống: 1 byte = 0xFF
            if (bytes[offset] == 0xFF) {
                board.setCell(x, y, Cell::empty());
                ++offset;
                continue;
            }

            // Từ đây trở đi, ô có ít nhất 2 byte: [id][state]
            if (offset + 1 >= bytes.size())
                throw runtime_error("Cell bi cat ngan tai vi tri " + to_string(i));

            uint8_t id    = bytes[offset];
            uint8_t state = bytes[offset + 1];
            offset += 2;

            // Đá (Rock)
            if (id == rockId) {
                board.setCell(x, y, Cell::rock());
                continue;
            }

            // Bom (Bomb): 3 byte, byte thứ 3 là timer
            if (id == bombId) {
                if (offset >= bytes.size())
                    throw runtime_error("Bomb timer bi cat ngan tai vi tri " + to_string(i));
                uint8_t timer = bytes[offset++];
                board.setCell(x, y, Cell::bomb(bombId, timer));
                continue;
            }

            // Hyper Cube: skin 0x09
            if (id == 0x09) {
                board.setCell(x, y, Cell::hyper());
                continue;
            }

            // Ngọc thường: id = color, state 01 = powered
            bool powered = (state == 0x01);
            board.setCell(x, y, Cell::gem(id, powered));
        }

        ParseResult result;
        result.rawBytes = bytes;
        result.board = board;
        return result;
    }

private:
    // Đọc toàn bộ file nhị phân vào vector
    static vector<uint8_t> readBinaryFile(const string& path) {
        ifstream file(path, ios::binary);
        if (!file) throw runtime_error("Khong mo duoc file: " + path);

        file.seekg(0, ios::end);
        auto size = file.tellg();
        if (size < 0) throw runtime_error("Loi doc kich thuoc file: " + path);
        file.seekg(0, ios::beg);

        vector<uint8_t> buffer(static_cast<size_t>(size));
        if (!buffer.empty())
            file.read(reinterpret_cast<char*>(buffer.data()), size);
        if (!file) throw runtime_error("Loi doc du lieu file: " + path);

        return buffer;
    }

    // Tìm chuỗi ASCII trong mảng byte
    static size_t findAsciiMarker(const vector<uint8_t>& data, const string& marker) {
        if (marker.empty() || data.size() < marker.size()) return string::npos;

        for (size_t i = 0; i + marker.size() <= data.size(); ++i) {
            bool match = true;
            for (size_t j = 0; j < marker.size(); ++j) {
                if (data[i + j] != static_cast<uint8_t>(marker[j])) {
                    match = false;
                    break;
                }
            }
            if (match) return i;
        }
        return string::npos;
    }

    // Xác định mapping Rock/Bomb bằng cách thử cả hai cách parse
    static pair<uint8_t, uint8_t> detectRockBombMapping(const vector<uint8_t>& bytes, size_t boardStart) {

        auto tryParse = [&](uint8_t /*rockId*/, uint8_t bombId) -> bool {
            size_t offset = boardStart;
            for (int i = 0; i < Board::NUM_CELLS; ++i) {
                if (offset >= bytes.size()) return false;

                if (bytes[offset] == 0xFF) {
                    ++offset;
                    continue;
                }

                if (offset + 1 >= bytes.size()) return false;
                uint8_t id = bytes[offset];
                offset += 2;

                if (id == bombId) {
                    if (offset >= bytes.size()) return false;
                    ++offset;
                }
            }
            return offset == bytes.size();
        };

        if (tryParse(0x07, 0x08)) return {0x07, 0x08};
        if (tryParse(0x08, 0x07)) return {0x08, 0x07};

        // Fallback: dùng byte tại offset 0x04
        uint8_t modeFlag = (bytes.size() > 0x04) ? bytes[0x04] : 0x01;
        if (modeFlag == 0x02) return {0x08, 0x07};
        return {0x07, 0x08};
    }
};

#endif