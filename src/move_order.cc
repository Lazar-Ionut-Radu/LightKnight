// move_order.cc
#include "move_order.h"

namespace lightknight::search {
    // Compute the score of the moves.
    void ScoreMoves(
        const std::vector<Move>& moves,
        std::vector<int>& scores,
        size_t num_moves,
        const Board& board,
        const TTEntry* tt_entry,
        const History& history,
        const Killers& killers,
        const int depth
    ) {
        for (size_t idx = 0; idx < num_moves; ++idx) {
            scores[idx] = ScoreMove(board, moves[idx], tt_entry, history, killers, depth);
        }
    }

    void ScoreQSMoves(
        const std::vector<Move>& moves,
        std::vector<int>& scores,
        size_t num_moves,
        const Board& board,
        const TTEntry* tt_entry
    ) {
        for (size_t idx = 0; idx < num_moves; ++idx) {
            scores[idx] = ScoreQSMove(board, moves[idx], tt_entry);
        }
    }

    // Returns a copy of the best move, swaps it in the vector to the last position and decrements
    // num_moves (effectively removing the move)
    Move PickMove(
        std::vector<Move>& moves,
        std::vector<int>& scores,
        size_t& num_moves
    ) {
        size_t best_idx = 0;

        for (size_t idx = 1; idx < num_moves; ++idx)
            if (scores[idx] > scores[best_idx])
                best_idx = idx;

        // Move the best move to last pos and decrement size (effectively removing it from
        // subsequent best move searches)
        --num_moves;
        
        std::swap(moves[best_idx], moves[num_moves]);
        std::swap(scores[best_idx], scores[num_moves]);

        return moves[num_moves];
    }
} // namespace lightknight::search
