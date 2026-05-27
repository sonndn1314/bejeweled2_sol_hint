#include "src/BpzReader.hpp"
#include "src/DeadlockSolver.hpp"
#include "src/GameSimulator.hpp"
#include "src/PathUtils.hpp"
#include "src/Solver.hpp"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>

using namespace std;

void traceLevel(const string& bpzPath) {
    if (!PathUtils::exists(bpzPath)) {
        cerr << "Loi: File khong ton tai: " << bpzPath << endl;
        return;
    }

    BpzReader reader;
    Solver solver;
    
    // Đọc file .bpz
    BpzReader::ParseResult parseResult;
    try {
        parseResult = reader.read(bpzPath);
    } catch (const exception& e) {
        cerr << "Loi doc file .bpz: " << e.what() << endl;
        return;
    }

    // Tạo tên file đầu ra: trace_[tên].txt
    string stemName = PathUtils::stem(bpzPath);
    string parentDir = PathUtils::parentPath(bpzPath);
    string outputPath = PathUtils::join(parentDir, "trace_" + stemName + ".txt");

    ofstream outFile(outputPath);
    if (!outFile) {
        cerr << "Loi: Khong the tao file output: " << outputPath << endl;
        return;
    }

    cout << "Dang giai man: " << bpzPath << endl;
    cout << "Kich thuoc file: " << parseResult.rawBytes.size() << " bytes." << endl;

    outFile << "=== TRACE MÂN CHƠI: " << PathUtils::filename(bpzPath) << " ===\n\n";
    outFile << "Trang thai bang dau ban dau:\n";
    parseResult.board.print(outFile);
    outFile << "================================\n\n";

    // Phân tích bảng ban đầu
    Board board = parseResult.board;
    GameSimulator::resolveBoard(board);

    // Giải màn chơi
    Solver::SolveResult solveResult = solver.solve(board);
    if (!solveResult.solved) {
        outFile << "Trinh giai thong thuong that bai. Thu sinh loi di deadlock...\n";
        DeadlockSolver deadlockSolver;
        auto deadlockResult = deadlockSolver.solve(board);
        if (deadlockResult.found) {
            solveResult.solved = true;
            solveResult.solutionMoves = deadlockResult.solutionMoves;
            solveResult.solutionBoards = deadlockResult.solutionBoards;
        }
    }

    if (solveResult.solved) {
        outFile << "Giai thanh cong voi " << solveResult.solutionMoves.size() << " nuoc di!\n\n";
        Board currentBoard = board;
        
        for (size_t i = 0; i < solveResult.solutionMoves.size(); ++i) {
            const Move& m = solveResult.solutionMoves[i];
            outFile << "Nuoc di " << i + 1 << ": Swap (" 
                    << (int)m.x1 << ", " << (int)m.y1 << ") <-> (" 
                    << (int)m.x2 << ", " << (int)m.y2 << ")\n";
            
            Cell c1 = currentBoard.getCell(m.x1, m.y1);
            Cell c2 = currentBoard.getCell(m.x2, m.y2);
            outFile << "Hoan doi " << c1.toString() << " tai (" << (int)m.x1 << "," << (int)m.y1 << ") voi "
                    << c2.toString() << " tai (" << (int)m.x2 << "," << (int)m.y2 << ")\n";

            currentBoard = solveResult.solutionBoards[i + 1];
            outFile << "Bang dau sau nuoc di " << i + 1 << ":\n";
            currentBoard.print(outFile);
            outFile << "--------------------------------\n\n";
        }
        cout << "Da xuat file trace thanh cong: " << outputPath << endl;
    } else {
        outFile << "Khong the tim thay loi giai cho man nay!\n";
        cout << "Khong giai duoc man choi. File trace da ghi nhan: " << outputPath << endl;
    }
}

int main(int argc, char** argv) {
    string bpzPath;
    if (argc > 1) {
        bpzPath = argv[1];
    } else {
        cout << "Nhap duong dan den file .bpz: ";
        getline(cin, bpzPath);
    }
    
    // Trim spaces
    while (!bpzPath.empty() && isspace(static_cast<unsigned char>(bpzPath.front()))) {
        bpzPath.erase(bpzPath.begin());
    }
    while (!bpzPath.empty() && isspace(static_cast<unsigned char>(bpzPath.back()))) {
        bpzPath.erase(bpzPath.end() - 1);
    }

    if (bpzPath.empty()) {
        cerr << "Loi: Duong dan khong duoc de trong." << endl;
        return 1;
    }

    traceLevel(bpzPath);
    return 0;
}
