#ifndef LIGHTKNIGHT_MOVE_ORDER_H
#define LIGHTKNIGHT_MOVE_ORDER_H

#include <cstddef>
#include <vector>

#include "board.h"
#include "transposition_table.h"
#include "move_search.h"

namespace lightknight::search {
    constexpr int kTTMoveScore = 10'000'000;
    constexpr int kCaptureQueenPromotionBase = 6'000'000;
    constexpr int kNoncaptureQueenPromotionBase = 5'000'000;
    constexpr int kWinningEqualCapturesBase = 4'000'000;
    constexpr int kUnderpromotionBase = 3'000'000;
    constexpr int kKillerMoveBase = 2'000'000;
    constexpr int kLosingCaptureBase = 1'000'000; 
    constexpr int kQuietMoveBase = 0;

    constexpr int kTTMoveScoreQS = 10'000'000;
    constexpr int kQueenPromotionBaseQS = 4'000'000;
    constexpr int kWinningEqualCaptureBaseQS = 3'000'000;
    constexpr int kUnderpromotionBaseQS = 2'000'000;
    constexpr int kLosingCaptureBaseQS = 1'000'000;
    constexpr int kQuietMoveBaseQS = 0;
    
    // From SEE values.
    constexpr auto BuildMvvLvaTable() {
        std::array<std::array<int, 6>, 5> table{};
        for (int v = 0; v < 5; ++v) {
            for (int a = 0; a < 6; ++a) {
                table[v][a] = 100 * kPieceValuesSEE[v] - kPieceValuesSEE[a];
            }
        }
        return table;
    }
    static constexpr auto kMVVLVAScore = BuildMvvLvaTable();
    
    //                                     P  N  B  R  Q  K  P  N  B  R  Q  K  Empty
    constexpr int kPieceIdx[kNumPieces] = {0, 1, 2, 3, 4, 5, 0, 1, 2, 3, 4, 5, -1};

    // Returns the score of a single move.
    inline int ScoreMove(
        const Board& board,
        const Move& move,
        const TTEntry* tt_entry,
        const History& history,
        const Killers& killers,
        const int depth
    ) {
        // TT Entry move first.
        if (tt_entry && move == tt_entry->move)
            return kTTMoveScore;

        const bool is_capture = move.IsCapture();
        const bool is_ep = move.GetMoveType() == MoveType::kEnPassant;
        const uint64_t from = move.OriginBB();
        const uint64_t to = move.DestBB();

        // Queen promotions:
        //  - captures, sorted by SEE
        //  - non-captures
        if (move.IsQueenPromotion()) {
            if (is_capture)
                return kCaptureQueenPromotionBase + board.StaticExchangeEval(from, to);
            else
                return kNoncaptureQueenPromotionBase;
        }

        // Captures
        if (is_capture) {
            // Not covered by SEE, throw it with the captures.
            if (is_ep)
                return kWinningEqualCapturesBase;
            
            int see = board.StaticExchangeEval(from, to);
            if (see >= 0)
                return kWinningEqualCapturesBase + see;
            else
                return kLosingCaptureBase + see;
        }

        // Underpromotions that are not captures, sorted by promotion piece type.
        if (move.IsUnderpromotion()) {
            const int prom_idx = static_cast<int>(move.PromPiece(Color::kWhite));
            return kUnderpromotionBase + prom_idx;
        }

        // Killer quiet moves (if they are the same ofc)
        //  - From this ply
        //  - From ply - 2
        for (int index = 0; index < killers.moves[depth].size(); index++) {
            if (killers.Get(depth, index) == move)
                return kKillerMoveBase + index + 100;
        }
        if (depth >= 2) {
            for (int index = 0; index < killers.moves[depth - 2].size(); index++) {
                if (killers.Get(depth - 2, index) == move)
                    return kKillerMoveBase + index;
            }
        }

        // Quiet moves sorted by the history heuristic.
        return kQuietMoveBase + history.Get(move, board.turn);
    }

    inline int ScoreQSMove(
        const Board& board,
        const Move& move,
        const TTEntry* tt_entry
    ) {
        // TT Entry move first.
        if (tt_entry && move == tt_entry->move)
            return kTTMoveScoreQS;

        const bool is_capture = move.IsCapture();
        const uint64_t from = move.OriginBB();
        const uint64_t to = move.DestBB();

        // Queen promotions, sorted by captured piece.
        if (move.IsQueenPromotion()) {
            int score = kQueenPromotionBaseQS;

            if (is_capture) {
                const int victim_idx = kPieceIdx[static_cast<int>(board.GetCapturedPiece(move))];
                score += victim_idx;
            }

            return score;
        }

        // Captures. Winning > Equal > Losing captures. Winning & equal is defined using MVV-LVA.
        // Moves that are MVV-LVA deems losing are classified with SEE into losing, equal, winning.
        if (is_capture) {
            const int victim_idx = kPieceIdx[static_cast<int>(board.GetCapturedPiece(move))];
            const int attacker_idx = kPieceIdx[static_cast<int>(board.GetMovedPiece(move))];
            
            assert(victim_idx >= 0 && victim_idx < 5); // No king. 
            assert(attacker_idx >= 0 && attacker_idx < 6); 

            // Winning or equal by MVV-LVA
            if (attacker_idx == 5 || attacker_idx < victim_idx || attacker_idx == victim_idx)
                return kWinningEqualCaptureBaseQS + kMVVLVAScore[victim_idx][attacker_idx];
            
            // losing capture as per MVV-LVA, reclassified by SEE.
            // Don't need to worry about ep, that's already equal (P-P)
            //
            // We do 100 * see because the MVV-LVA table has 100v - a, so that they are (kind of)
            // comparable.  
            int see = board.StaticExchangeEval(from, to);
            if (see >= 0)
                return kWinningEqualCaptureBaseQS + 100 * see;
            else
                return kLosingCaptureBaseQS + 100 * see;
        }

        // Underpromotions that are not captures, sorted by promotion piece type.
        if (move.IsUnderpromotion()) {
            const int prom_idx = static_cast<int>(move.PromPiece(Color::kWhite));
            return kUnderpromotionBaseQS + prom_idx;
        }

        // If there are quiet moves, no history here.
        // These moves are for covering check, it follows that capturing the checker is to be
        // preffered over only blocking.
        return kQuietMoveBaseQS;
    }

    // Returns the score of a single move.
    inline int ScoreMove(
        const Board& board,
        const Move& move,
        const TTEntry* tt_entry,
        const History& history,
        const Killers& killers,
        const int depth
    );

    // Score moves for Quiescence search.
    inline int ScoreQSMove(
        const Board& board,
        const Move& move,
        const TTEntry* tt_entry
    );

    // Compute the score of the moves.
    void ScoreMoves(
        const std::vector<Move>& moves,
        std::vector<int>& scores,
        size_t num_moves,
        const Board& board,
        const TTEntry* tt_entry,
        const History& history,
        const Killers& Killers,
        const int depth
    );

    // Compute the score of moves for Quiescence search.
    void ScoreQSMoves(
        const std::vector<Move>& moves,
        std::vector<int>& scores,
        size_t num_moves,
        const Board& board,
        const TTEntry* tt_entry
    );

    // Returns a copy of the best move, swaps it in the vector to the last position and decrements
    // num_moves (effectively removing the move)
    Move PickMove(
        std::vector<Move>& moves,
        std::vector<int>& scores,
        size_t& num_moves
    );
} // namespace lightknight::search

#endif // LIGHTKNIGHT_MOVE_ORDER_H