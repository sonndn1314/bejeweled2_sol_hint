// ============================================================
//  bej2_solver_oop.cpp  –  C++11 build cho Bejeweled 2 Puzzle Solver
// ============================================================

#include "src/BpzReader.hpp"
#include "src/GameSimulator.hpp"
#include "src/PathUtils.hpp"
#include "src/Solver.hpp"
#include "src/DeadlockSolver.hpp"
#include "src/SolWriter.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// ----- Hướng dẫn sử dụng -----
static void printUsage() {
    cerr << "Bejeweled 2 Puzzle Solver (C++11)\n"
              << "===============================\n\n"
              << "Cach dung:\n"
              << "  Giai tat ca file .bpz trong thu muc:\n"
              << "    bej2_solver_old.exe <bpz_dir> <output_dir>\n"
              << "    bej2_solver_old.exe --all <bpz_dir> <output_dir>\n";
}

static string trim(string value) {
    while (!value.empty() && isspace(static_cast<unsigned char>(value.front()))) {
        value.erase(value.begin());
    }
    while (!value.empty() && isspace(static_cast<unsigned char>(value.back()))) {
        value.erase(value.end() - 1);
    }
    return value;
}

static string promptLine(const string& label) {
    cout << label;
    string line;
    getline(cin, line);
    return trim(line);
}

static string promptExistingDirectory(const string& label) {
    while (true) {
        string input = promptLine(label);
        if (input.empty()) {
            cout << "Duong dan khong duoc de trong.\n";
            continue;
        }
        if (!PathUtils::exists(input) || !PathUtils::isDirectory(input)) {
            cout << "Thu muc khong ton tai: " << input << "\n";
            continue;
        }
        return PathUtils::normalizeSeparators(input);
    }
}

static string promptOutputDirectory(const string& label) {
    while (true) {
        string input = promptLine(label);
        if (input.empty()) {
            cout << "Duong dan khong duoc de trong.\n";
            continue;
        }
        if (PathUtils::exists(input) && !PathUtils::isDirectory(input)) {
            cout << "Duong dan da ton tai nhung khong phai thu muc: " << input << "\n";
            continue;
        }
        return PathUtils::normalizeSeparators(input);
    }
}

static int solveAllFiles(const string& bpzDir, const string& outputDir) {
    if (!PathUtils::createDirectories(outputDir)) {
        throw runtime_error("Khong tao duoc thu muc output: " + outputDir);
    }

    BpzReader reader;
    Solver solver;
    SolWriter writer;

    int successCount = 0;
    int failCount = 0;
    int errorCount = 0;

    vector<string> files = PathUtils::listFiles(bpzDir);
    for (size_t i = 0; i < files.size(); ++i) {
        const string& bpzPath = files[i];
        if (PathUtils::extension(bpzPath) != ".bpz") continue;

        string outputPath = PathUtils::join(outputDir, PathUtils::filename(bpzPath));
        outputPath = PathUtils::replaceExtension(outputPath, ".sol");

        try {
            cerr << "\n--- " << PathUtils::filename(bpzPath) << " ---\n";
            BpzReader::ParseResult parseResult = reader.read(bpzPath);
            GameSimulator::resolveBoard(parseResult.board);
            Solver::SolveResult solveResult = solver.solve(parseResult.board);
            if (!solveResult.solved) {
                cerr << "[Solver] Khong tim thay loi giai sach, thu sinh loi di deadlock (m\u00e0n khong co hint)...\n";
                DeadlockSolver deadlockSolver;
                auto deadlockResult = deadlockSolver.solve(parseResult.board);
                if (deadlockResult.found) {
                    solveResult.solved = true;
                    solveResult.solutionMoves = deadlockResult.solutionMoves;
                    solveResult.solutionBoards = deadlockResult.solutionBoards;
                    solveResult.statesExplored += deadlockResult.statesExplored;
                }
            }
            writer.write(outputPath, solveResult);

            if (solveResult.solved) {
                ++successCount;
                cerr << "[OK] " << solveResult.solutionMoves.size() << " nuoc di\n";
            } else {
                ++failCount;
                cerr << "[!!] Khong giai duoc\n";
            }
        } catch (const exception& e) {
            ++errorCount;
            cerr << "[LOI] " << PathUtils::filename(bpzPath)
                      << ": " << e.what() << "\n";
        }
    }

    cerr << "\n======== TONG KET ========\n"
              << "Giai thanh cong: " << successCount << "\n"
              << "Khong giai duoc: " << failCount << "\n"
              << "Loi doc/ghi:     " << errorCount << "\n";

    return (failCount + errorCount == 0) ? 0 : 1;
}

static int runInteractiveMenu() {
    cout << "Bejeweled 2 Puzzle Solver (C++11) - Chay tat ca file\n"
              << "=================================================\n";
    string bpzDir = promptExistingDirectory("Nhap duong dan thu muc chua file .bpz: ");
    string outputDir = promptOutputDirectory("Nhap duong dan thu muc luu file .sol: ");
    return solveAllFiles(bpzDir, outputDir);
}

int main(int argc, char** argv) {
    try {
        if (argc == 1) {
            return runInteractiveMenu();
        }

        string firstArg = argv[1];
        if (firstArg == "--all") {
            if (argc == 4) {
                return solveAllFiles(argv[2], argv[3]);
            }
            printUsage();
            return 2;
        }

        if (argc == 3) {
            return solveAllFiles(argv[1], argv[2]);
        }

        printUsage();
        return 2;
    } catch (const exception& e) {
        cerr << "[FATAL] " << e.what() << "\n";
        return 1;
    }
}
