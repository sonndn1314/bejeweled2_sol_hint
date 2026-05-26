#pragma once
#include "Move.hpp"
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct SolHint {
    uint8_t rawPos;
    uint16_t nextState;
    uint8_t padding;

    SolHint() : rawPos(0), nextState(0), padding(0) {}
};

struct SolFile {
    uint16_t startState;
    uint16_t totalStates;
    vector<vector<SolHint>> states;

    SolFile() : startState(0), totalStates(0), states() {}
};

class SolReader {
public:
    SolFile read(const string& path) const {
        vector<uint8_t> bytes = readBinaryFile(path);
        if (bytes.size() < 15) {
            throw runtime_error("File .sol qua nho: " + path);
        }

        const uint8_t magic[] = {0x02, 0xB0, 0x37, 0x13, 0x02, 0x00};
        for (int i = 0; i < 6; ++i) {
            if (bytes[i] != magic[i]) {
                throw runtime_error("File .sol co magic sai: " + path);
            }
        }

        SolFile sol;
        sol.startState = readU16LE(bytes, 10);
        sol.totalStates = readU16LE(bytes, 12);
        if (sol.totalStates == 0) {
            throw runtime_error("File .sol co totalStates = 0: " + path);
        }
        sol.states.resize(sol.totalStates);

        size_t offset = 15;
        for (uint16_t state = 1; state < sol.totalStates; ++state) {
            if (offset >= bytes.size()) {
                throw runtime_error("Du lieu state .sol bi cat ngan: " + path);
            }
            uint8_t hintCount = bytes[offset++];
            for (uint8_t i = 0; i < hintCount; ++i) {
                if (offset + 4 > bytes.size()) {
                    throw runtime_error("Du lieu hint .sol bi cat ngan: " + path);
                }
                SolHint hint;
                hint.rawPos = bytes[offset++];
                hint.nextState = readU16LE(bytes, offset);
                offset += 2;
                hint.padding = bytes[offset++];
                sol.states[state].push_back(hint);
            }
        }

        if (offset != bytes.size()) {
            throw runtime_error("File .sol co byte du thua: " + path);
        }
        return sol;
    }

    static bool moveMatchesPos(const Move& move, uint8_t rawPos) {
        if (move.x1 == move.x2) {
            uint8_t yDown = move.y1 > move.y2 ? move.y1 : move.y2;
            return rawPos == static_cast<uint8_t>(0x40 + yDown * 8 + move.x1);
        }
        if (move.y1 == move.y2) {
            uint8_t xRight = move.x1 > move.x2 ? move.x1 : move.x2;
            return rawPos == static_cast<uint8_t>(move.y1 * 8 + xRight);
        }
        return false;
    }

private:
    static uint16_t readU16LE(const vector<uint8_t>& bytes, size_t offset) {
        return static_cast<uint16_t>(bytes[offset] | (static_cast<uint16_t>(bytes[offset + 1]) << 8));
    }

    static vector<uint8_t> readBinaryFile(const string& path) {
        ifstream file(path.c_str(), ios::binary);
        if (!file) throw runtime_error("Khong mo duoc file: " + path);
        return vector<uint8_t>(istreambuf_iterator<char>(file),
                               istreambuf_iterator<char>());
    }
};
