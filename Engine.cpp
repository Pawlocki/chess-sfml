module;
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>
#include <windows.h>
#include <iostream>

module chess.engine;

import chess.board;
import chess.game;
import chess.pieces;

namespace {

struct HandleCloser {
    void operator()(HANDLE handle) const noexcept { CloseHandle(handle); }
};

using UniqueHandle = std::unique_ptr<void, HandleCloser>;

struct StockfishProcess {
    UniqueHandle process;
    UniqueHandle stdin_writer;
    UniqueHandle stdout_reader;
    std::string pending_output;
};

[[noreturn]] void throw_windows_error(const char *operation) {
    const DWORD error = GetLastError();
    throw std::system_error(static_cast<int>(error), std::system_category(), operation);
}

StockfishProcess start_stockfish(const std::wstring &exe_path) {
    SECURITY_ATTRIBUTES security{};
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    HANDLE read_end{};
    HANDLE write_end{};

    if (!CreatePipe(&read_end, &write_end, &security, 0)) {
        throw_windows_error("CreatePipe for Stockfish stdin");
    }
    UniqueHandle child_stdin(read_end);
    UniqueHandle parent_writer(write_end);

    if (!CreatePipe(&read_end, &write_end, &security, 0)) {
        throw_windows_error("CreatePipe for Stockfish stdout");
    }
    UniqueHandle parent_reader(read_end);
    UniqueHandle child_stdout(write_end);

    if (!SetHandleInformation(parent_writer.get(), HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(parent_reader.get(), HANDLE_FLAG_INHERIT, 0)) {
        throw_windows_error("SetHandleInformation");
    }

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = child_stdin.get();
    startup.hStdOutput = child_stdout.get();
    startup.hStdError = child_stdout.get();

    PROCESS_INFORMATION process_info{};

    if (!CreateProcessW(exe_path.c_str(), nullptr, nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &startup, &process_info)) {
        throw_windows_error("CreateProcessW for Stockfish");
    }

    CloseHandle(process_info.hThread);

    return {UniqueHandle(process_info.hProcess), std::move(parent_writer),
            std::move(parent_reader)};
}

void send_uci(const StockfishProcess &stockfish) {
    constexpr char command[] = "uci\n";
    constexpr DWORD command_size = sizeof(command) - 1;
    DWORD bytes_written{};

    if (!WriteFile(stockfish.stdin_writer.get(), command, command_size, &bytes_written, nullptr)) {
        throw_windows_error("WriteFile to Stockfish stdin");
    }
}

std::string read_uci_line(StockfishProcess &stockfish) {
    char buffer[4096];
    DWORD bytes_read{};

    while (stockfish.pending_output.find('\n') == std::string::npos) {
        if (!ReadFile(stockfish.stdout_reader.get(), buffer, sizeof(buffer), &bytes_read,
                      nullptr)) {
            throw_windows_error("ReadFile from Stockfish stdout");
        }
        stockfish.pending_output.append(buffer, bytes_read);
    }

    const auto newline_pos = stockfish.pending_output.find('\n');
    std::string line = stockfish.pending_output.substr(0, newline_pos);
    stockfish.pending_output.erase(0, newline_pos + 1);

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    return line;
}
}

void test_stockfish(const std::wstring & exe_path) {
    auto stockfish = start_stockfish(exe_path);
    send_uci(stockfish);

    while (true) {
        const std::string line = read_uci_line(stockfish);
        std::cout << line << '\n';

        if (line == "uciok") {
            break;
        }
    }
}

std::string to_uci_move(const PlayedMove &played_move) {
    std::string result;

    result.push_back(static_cast<char>(played_move.move.from.column + 'a'));
    result.push_back(static_cast<char>(played_move.move.from.row + '1'));
    result.push_back(static_cast<char>(played_move.move.to.column + 'a'));
    result.push_back(static_cast<char>(played_move.move.to.row + '1'));

    if (played_move.promotion.has_value()) {
        switch (played_move.promotion.value()) {
        case PieceType::Rook:
            result.push_back('r');
            break;
        case PieceType::Knight:
            result.push_back('n');
            break;
        case PieceType::Bishop:
            result.push_back('b');
            break;
        case PieceType::Queen:
            result.push_back('q');
            break;
        case PieceType::King:
        case PieceType::Pawn:
            throw std::logic_error("Invalid promotion piece");
        }
    }

    return result;
}

std::string build_uci_position(const std::vector<PlayedMove> &played_moves) {
    std::string result = "position startpos";

    if (!played_moves.empty()) {
        result.append(" moves");
    }

    for (const PlayedMove &played_move : played_moves) {
        result.append(' ' + to_uci_move(played_move));
    }

    return result;
}

