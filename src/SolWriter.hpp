#ifndef SOLWRITER_H
#define SOLWRITER_H
#include "Move.hpp"
#include "Solver.hpp"
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

//  Cấu trúc file .sol:
//    ┌──────────────────────────────────────────────────────┐
//    │ Offset │ Kích thước │ Mô tả                          │
//    ├────────┼────────────┼───────────────────────────────-┤
//    │ 0x00   │ 6 byte     │ Magic: 02 B0 37 13 02 00       │
//    │ 0x06   │ 4 byte     │ Puzzle ID (giữ nguyên từ game) │
//    │ 0x0A   │ 2 byte LE  │ Starting State ID              │
//    │ 0x0C   │ 2 byte LE  │ Total States (bao gồm state 0) │
//    │ 0x0E   │ 1 byte     │ Cố định: 00                    │
//    │ 0x0F   │ ...        │ Dữ liệu States 1..N-1          │
//    └──────────────────────────────────────────────────────┘
//
//    Mỗi State:
//      [hintCount: u8]
//      + hintCount × { [pos: u8] [nextState: u16 LE] [00: u8] }
//
//    State 0 = trạng thái "đã giải" (implicit, không ghi ra file).
//    State cuối trỏ về State 0 để báo hiệu giải xong.
//
//    Nếu puzzle không giải được → hintCount = 0 (No Longer Solvable).
// ============================================================

class SolWriter {
public:
    /// Ghi file .sol từ kết quả Solver.
    ///
    /// @param outputPath   Đường dẫn file .sol đầu ra
    /// @param solveResult  Kết quả từ Solver::solve()
    void write(const string& outputPath,
               const Solver::SolveResult& solveResult) const {

        vector<uint8_t> buffer;
        buffer.reserve(1024);

        // ----- Ghi header 10 byte (magic + puzzle ID = 0) -----
        vector<uint8_t> header10 = createDefaultHeader();
        appendBytes(buffer, header10);

        if (!solveResult.solved || solveResult.solutionMoves.empty()) {
            // === KHÔNG GIẢI ĐƯỢC hoặc đã giải sẵn ===
            // Tổng states = 2 (state 0 = solved implicit, state 1 = dead-end)
            uint16_t startState  = 1;
            uint16_t totalStates = 2;
            appendU16LE(buffer, startState);   // 0x0A: starting state
            appendU16LE(buffer, totalStates);  // 0x0C: total states
            appendU8(buffer, 0x00);            // 0x0E: fixed

            // State 1: 0 hints → "No Longer Solvable"
            appendU8(buffer, 0x00);
        } else {
            // === CÓ LỜI GIẢI ===
            // States: 0 (solved implicit) + 1..N (mỗi state = 1 nước đi)
            size_t numMoves      = solveResult.solutionMoves.size();
            uint16_t startState  = 1;
            uint16_t totalStates = static_cast<uint16_t>(numMoves + 1);

            appendU16LE(buffer, startState);   // 0x0A
            appendU16LE(buffer, totalStates);  // 0x0C
            appendU8(buffer, 0x00);            // 0x0E

            // ----- Ghi từng State (1 hint mỗi state) -----
            for (size_t i = 0; i < numMoves; ++i) {
                const Move& move = solveResult.solutionMoves[i];
                uint8_t pos = move.toSolPos(solveResult.solutionBoards[i]);

                // nextState: state tiếp theo, hoặc 0 nếu là bước cuối (→ solved)
                uint16_t nextState;
                if (i + 1 < numMoves) {
                    nextState = static_cast<uint16_t>(i + 2);  // state i+2 (1-indexed)
                } else {
                    nextState = 0;  // → state 0 = solved
                }

                appendU8(buffer, 1);            // Byte 1: Số hints = 1
                appendU8(buffer, pos);          // Byte 2: Arrow position
                appendU16LE(buffer, nextState); // Byte 3-4: Next state ID
                appendU8(buffer, 0x00);         // Byte 5: Padding cố định
            }
        }

        // ----- Ghi ra file -----
        writeBinaryFile(outputPath, buffer);
    }

    /// Tạo header mặc định (magic + puzzle ID = 0).
    /// Dùng khi không có file .sol mẫu.
    static vector<uint8_t> createDefaultHeader() {
        return {0x02, 0xB0, 0x37, 0x13, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00};
    }

private:
    // ----- Helper ghi byte vào buffer -----
    static void appendU8(vector<uint8_t>& buf, uint8_t v) {
        buf.push_back(v);
    }

    static void appendU16LE(vector<uint8_t>& buf, uint16_t v) {
        buf.push_back(static_cast<uint8_t>(v & 0xFF));
        buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    static void appendBytes(vector<uint8_t>& buf, const vector<uint8_t>& data) {
        buf.insert(buf.end(), data.begin(), data.end());
    }

    // ----- Đọc file nhị phân -----
    static vector<uint8_t> readBinaryFile(const string& path) {
        ifstream f(path, ios::binary);
        if (!f) throw runtime_error("Khong mo duoc file: " + path);
        f.seekg(0, ios::end);
        auto size = f.tellg();
        if (size < 0) throw runtime_error("Loi doc kich thuoc file: " + path);
        f.seekg(0, ios::beg);
        vector<uint8_t> buf(static_cast<size_t>(size));
        if (!buf.empty()) f.read(reinterpret_cast<char*>(buf.data()), size);
        return buf;
    }

    // ----- Ghi file nhị phân -----
    static void writeBinaryFile(const string& path, const vector<uint8_t>& data) {
        ofstream f(path, ios::binary);
        if (!f) throw runtime_error("Khong ghi duoc file: " + path);
        if (!data.empty())
            f.write(reinterpret_cast<const char*>(data.data()), static_cast<streamsize>(data.size()));
        if (!f) throw runtime_error("Loi ghi file: " + path);
    }
};

#endif