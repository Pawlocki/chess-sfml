module;
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

export module chess.engine;

import chess.game;

export std::string to_uci_move(const PlayedMove &);
export std::string build_uci_position(const std::vector<PlayedMove> &);

export class StockfishEngine {
  private:
    struct Impl;
    std::unique_ptr<Impl> impl;
  public:
    explicit StockfishEngine(const std::wstring &exe_path);
    ~StockfishEngine();
    void request_move(std::string position);
    std::optional<PlayedMove> try_take_move();
};