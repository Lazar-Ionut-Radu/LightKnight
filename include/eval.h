#ifndef LIGHTKNIGHT_EVAL_H
#define LIGHTKNIGHT_EVAL_H

#include <cstddef>
#include "board.h"
#include "types.h"
#include "params.h"
#include "pawn_hash.h"

namespace lightknight::eval {
    inline constexpr size_t kNumGamePhases = 2;
    enum GamePhase : uint8_t {
        kMG,
        kEG
    };

    // Tapered eval.
    int ComputeGamePhase(const Board& board);
    int ComputeWeightedEval(int phase, int mg_eval, int eg_eval);

    // Helpers.
    template <Piece piece_type>
    int GetPieceMobility(const Board& board, Square piece_sq);
    uint64_t PassedPawnsBB(const Board& board, Color color);
    uint64_t IsolatedPawnsBB(const Board& board, Color color);
    uint64_t ProtectedPawnsBB(const Board& board, Color color);
    uint64_t ConnectedPawnsBB(const Board& board, Color color);

    // From white's perspective.
    std::pair<int, int> EvaluateMaterial(const Board& board, const parameters::EngineParameters& params);
    std::pair<int, int> EvaluatePieceSquare(const Board& board, const parameters::EngineParameters& params);
    std::pair<int, int> EvaluateMobility(const Board& board, const parameters::EngineParameters& params);
    std::pair<int, int> EvaluatePawns(const Board& board, const parameters::EngineParameters& params, PawnHash& pawn_hash);
    std::pair<int, int> EvaluateKings(const Board& board, const parameters::EngineParameters& params);

    // From the perspective of the player whose turn it is.
    std::pair<int, int> Evaluate_(const Board& board, const parameters::EngineParameters& params, PawnHash& pawn_hash);
    int Evaluate(const Board& board, const parameters::EngineParameters& params, PawnHash& pawn_hash);
} // namespace lightknight::eval

#endif // LIGHTKNIGHT_EVAL_H
