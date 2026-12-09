module;
#include <condition_variable>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>
#include <windows.h>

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

void send_uci_command(const StockfishProcess &stockfish, std::string command) {
    command.push_back('\n');
    const DWORD command_size = static_cast<DWORD>(command.size());
    DWORD bytes_written{};

    if (!WriteFile(stockfish.stdin_writer.get(), command.data(), command_size, &bytes_written,
                   nullptr)) {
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

void initialize_uci(StockfishProcess &stockfish) {
    send_uci_command(stockfish, "uci");

    while (true) {
        const std::string line = read_uci_line(stockfish);
        std::cout << line << '\n';

        if (line == "uciok") {
            break;
        }
    }

    send_uci_command(stockfish, "isready");

    while (true) {
        const std::string line = read_uci_line(stockfish);
        std::cout << line << '\n';

        if (line == "readyok") {
            break;
        }
    }
}

std::optional<PlayedMove> parse_uci_move(const std::string &move) {
    const size_t move_size = move.size();
    if (move_size != 4 && move_size != 5) {
        return std::nullopt;
    }

    if (move[0] < 'a' || move[0] > 'h' || move[2] < 'a' || move[2] > 'h' || move[1] < '1' ||
        move[1] > '8' || move[3] < '1' || move[3] > '8') {
        return std::nullopt;
    }

    Square from{move[1] - '1', move[0] - 'a'};
    Square to{move[3] - '1', move[2] - 'a'};

    if (move_size == 4) {
        return PlayedMove{Move{from, to}, std::nullopt};
    }

    switch (move[4]) {
    case 'r':
        return PlayedMove{Move{from, to}, PieceType::Rook};
    case 'n':
        return PlayedMove{Move{from, to}, PieceType::Knight};
    case 'b':
        return PlayedMove{Move{from, to}, PieceType::Bishop};
    case 'q':
        return PlayedMove{Move{from, to}, PieceType::Queen};
    default:
        return std::nullopt;
    }
}

std::optional<PlayedMove> request_best_move(StockfishProcess &stockfish,
                                            const std::string &position) {
    send_uci_command(stockfish, position);
    send_uci_command(stockfish, "go movetime 300");

    while (true) {
        std::string line = read_uci_line(stockfish);
        constexpr char prefix[] = "bestmove ";

        if (!line.starts_with(prefix)) {
            continue;
        }

        const auto start = sizeof(prefix) - 1;
        const auto end = line.find(' ', start);
        const std::string move = line.substr(start, end - start);

        if (move.empty()) {
            throw std::runtime_error("Stockfish returned bestmove without a move");
        }
        return parse_uci_move(move);
    }
}
}

struct StockfishEngine::Impl {
    std::mutex mutex;
    std::condition_variable_any request_available;

    std::optional<std::string> pending_position;
    std::optional<PlayedMove> ready_move;

    std::exception_ptr error;
    std::jthread worker;
};

StockfishEngine::~StockfishEngine() = default;

StockfishEngine::StockfishEngine(const std::wstring &exe_path) : impl(std::make_unique<Impl>()) {
    impl->worker = std::jthread([state = impl.get(), exe_path](std::stop_token stop) {
        try {
            auto stockfish = start_stockfish(exe_path);
            initialize_uci(stockfish);

            while (true) {
                std::string position;

                {
                    std::unique_lock lock(state->mutex);
                    state->request_available.wait(
                        lock, stop, [state] { return state->pending_position.has_value(); });

                    if (stop.stop_requested()) {
                        break;
                    }

                    position = std::move(*state->pending_position);
                    state->pending_position.reset();
                }

                auto move = request_best_move(stockfish, position);
                if(!move.has_value()) {
                    throw std::runtime_error("Stockfish returned no valid move for position: " + position);
                }

                {
                    std::lock_guard lock(state->mutex);
                    state->ready_move = std::move(move);
                }
            }

            send_uci_command(stockfish, "quit");
        } catch (...) {
            std::lock_guard lock(state->mutex);
            state->error = std::current_exception();
        }
    });
}

void StockfishEngine::request_move(std::string position) {
    {
        std::lock_guard lock(impl->mutex);

        if (impl->error) {
            std::rethrow_exception(impl->error);
        }

        impl->pending_position = std::move(position);
    }

    impl->request_available.notify_one();
}

std::optional<PlayedMove> StockfishEngine::try_take_move() {

    std::lock_guard lock(impl->mutex);

    if (impl->error) {
        std::rethrow_exception(impl->error);
    }

    return std::exchange(impl->ready_move, std::nullopt);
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
