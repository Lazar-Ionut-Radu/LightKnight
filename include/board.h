#ifndef LIGHTKNIGHT_BOARD_H
#define LIGHTKNIGHT_BOARD_H

#include <cstdint>
#include <array>
#include <string>
#include <vector>
#include "types.h"

namespace lightknight {
    static constexpr int kPieceValuesSEE[] = {
        100,     // kWhitePawn
        320,     // kWhiteKnight
        330,     // kWhiteBishop
        500,     // kWhiteRook
        900,     // kWhiteQueen
        8'000,   // kWhiteKing
        100,     // kBlackPawn
        320,     // kBlackKnight
        330,     // kBlackBishop
        500,     // kBlackRook
        900,     // kBlackQueen
        8'000,   // kBlackKing
    };

    // https://chessprogramming.org/Tapered_Eval
    // Weights for computing the game phase for tapered eval.
    inline constexpr int kGamePhaseWeights[lightknight::kNumPieces] = {
    //  P  N  B  R  Q  K  P  N  B  R  Q  K  Empty
        0, 1, 1, 2, 4, 0, 0, 1, 1, 2, 4, 0, 0
    };
    inline constexpr int kStartingGamePhase = kGamePhaseWeights[Piece::kWhitePawn] * 16 
        + kGamePhaseWeights[Piece::kWhiteKnight] * 4 + kGamePhaseWeights[Piece::kWhiteBishop] * 4
        + kGamePhaseWeights[Piece::kWhiteRook] * 4 + kGamePhaseWeights[Piece::kWhiteQueen] * 2;

    struct PinInfo {
        uint64_t pinned_bb;
        uint64_t pinners_bb;
    };

    class Board {
    public:
        // Array of bitboards, one for each piece type, specifying their positions on the table.
        std::array<uint64_t, kNumPieces> piece_bitboards;
        std::array<uint64_t, kNumColors> color_bitboards;

        uint8_t castling;
        lightknight::Color turn;
        // Specifies the target square (if any) an en passant capture can be done.
        uint64_t en_passant;
        // Counts the number of half moves (one side) since the last capture or pawn advancement.
        // Used for the 50 rule move.
        int halfmoves;
        // Counts the number of moves played in the game. Starts at 1 and is incremented after
        // black's move.
        int fullmoves;

        // Hoshes for TT and Pawn Hash.
        uint64_t zobrist_hash = 0ULL;
        uint64_t pawn_zobrist_hash = 0ULL;
        int game_phase = kStartingGamePhase;

        // Pinned pieces bb.
        std::array<uint64_t, kNumColors> pins_diagonal_bitboard;
        std::array<uint64_t, kNumColors> pins_straight_bitboard;

        // History of positions (their hashes) for finding repetitions inside the search function.
        std::vector<uint64_t> hashes_history;

        // Constructors
        Board();
        explicit Board(const std::string& fen);
        ~Board() = default;

        // Only checks if the fen string is valid, not if the resulting position is.
        void FromFEN(const std::string& fen);

        // Does not check the validity of the data, only for testing purposes.
        static Board FromRaw(
            const std::array<uint64_t, kNumPieces>& piece_bitboards,
            Color turn,
            uint8_t castling,
            int en_passant_square,
            int halfmoves,
            int fullmoves
        );

        uint64_t ComputeZobristHash() const;
        uint64_t ComputePawnZobristHash() const;
        int ComputeGamePhase() const;

        uint64_t DefendedBB(Color color, uint64_t blockers) const;
        uint64_t DefendedBB(Color color) const;
        uint64_t AttackersBB(uint64_t square_bb, Color my_color) const;
        bool IsSquareAttacked(uint64_t square_bb, Color my_color) const;
        
        bool IsInCheck(Color color) const;
        bool IsCheckMate(std::vector<lightknight::Move> &moves) const;
        bool IsStaleMate(std::vector<lightknight::Move> &moves) const;

        PinInfo GetAbsolutePinsInfo(Color my_color) const;

        // Considers the last 'search_ply' positions to be from a search tree rather than played in
        // the game. If the current position occured twice within the search tree or three times
        // within the whole history the function returns true. To check true 3 fold repetition keep
        // 'search_ply' equal to 0.
        bool IsRepetition(int search_ply = 0) const;

        lightknight::Piece GetPiece(uint64_t square_bb) const;
        void MovePiece(uint64_t from, uint64_t to);
        void PutPiece(lightknight::Piece piece, uint64_t sq);
        void RemovePiece(uint64_t sq);
        void UpdateCastlingRights(uint64_t from, uint64_t to);
        
        void MakeMove(lightknight::Move move, lightknight::UndoMoveInfo& undo);
        void UnmakeMove(lightknight::Move move, const lightknight::UndoMoveInfo& undo);
    
        void MakeNullMove(lightknight::UndoMoveInfo& undo);
        void UnmakeNullMove(lightknight::UndoMoveInfo& undo);
        
        bool IsCapture(Move move) const;
        Piece GetCapturedPiece(Move move) const;
        Piece GetMovedPiece(Move move) const;

        int StaticExchangeEval(uint64_t from, uint64_t to) const;
    }; // class Board
} // namespace lightknight

#endif // LIGHTKNIGHT_BOARD_H
