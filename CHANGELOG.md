# Changelog

All notable changes to LightKnight are documented in this file.

## [0.5.1]
### Added
- Board::MakeNullMove(), Board::UnmakeNullMove()
- Null move pruning (R=2 or 3 when max_depth > 6)

## [0.5.0]

### Added
- Delta Pruning, that skips searching capture moves in QS when not in check, not promoting and the captured piece + a margin does not manage to raise alpha. Also disabled in late endgames (when game_phase <= 4). In other words, a heuristic for telling if a capture is good enough to consider. 
- Deep futility pruning, for nodes with 2 (or 3 when max_depth > 6) depth remaining.

### Fixed
- Fixed a bug in the search function where a move leading to 3 fold repetition is chosen even if it has a positive score. Happened because previously it was possible to do a TT cutoff at the root node, while 3-fold repetition is not checked there. Now TT cutoffs happen only after the root node. It does seem to translate to a loss of ELO, at least for self-play, fast time controls. It is probably because of the need to search more nodes.

### Changes
- Moved the game_phase calculation from eval.h into the Board class. Now the game_phase is computed at board initialization and is incremented with MakeMove UnmakeMove.

## [0.4.4] - 2026-12-05

### Added
- A Static Exchange Evaluation that takes promotions (to a queen) and king captures into consideration. Does not consider en passant and the whether or not captures leave the king into check (it's a heuristic after all)

### Changed
- Move ordering. Captures are classified into Winning+Equal / Losing with SEE. QS captures that MVV-LVA deems losing are reclassified using SEE. SEE is not run on QS moves that are winning or equal by MVV-LVA.

## [0.4.3] - 2026-09-17

### Added
- Pawn Hashtable to score pawn evaluations. 
- Zobrist hash only for pawns + en passant.
- Functions that compute bitboard of pinned / pinner pieces: Board::GetAbsolutePinInfo(), compute bitboard of pieces that attack a particular square Board::IsSquareAttacked() and bitboard of squares defended by the pieces of a player Board::DefendedBB(). Not the best names.

### Changed
- Forward Fill bitboards used for pawn evaluation are computed now at compile time.
- Attack bitboards of pieces, along with magic bitboards code is now placed in types.h, where the other bitboard related functions are placed.
- Legal move generation rewritten, making use of bitboards of pinned / pinner bitboards, so that we don't explicitly test that the king is left in check.
- A move is now represented with 32 bits, it also stores if it was a capture or not to avoid too many calls to IsCapture() during move ordering. Also, many of its functions were renamed.
- Evaluation helper functions now return a pair of integers, midgame and endgame values, removing some code that ran twice needlessly.

## [0.4.2] - 2026-08-18

### Fixed
- History heuristic bug where history scores would get so big causing them to be picked first. Changed the formula for updating scores and bounded them.
- History heuristic bug where penalties would be applied to moves not searched rather than searched moves.

### Added
- Killer heuristic: 2 moves per ply. Search first killers from this ply then from 2 plies ago.

## [0.4.1] - 2026-08-17

### Added
- History Heuristic, to order quiet moves. Bonus of ``depth*depth`` for moves that cause a cutoff, penalty of ``depth*depth/2`` for moves searched before a move causing a cutoff.

## [0.4.0] - 2026-08-17

### Changed
- Refactored engine parameters into their own file (params.h/params.cc). They are now owned by the engine class and given to the search / eval functions explicitly.

### Added
- Functions to save/load parameters from a .csv file.
- UCI option and setoptions command support.
- The following options:
    - Hash: for setting the transposition table size in MB
    - ParametersFile: specify path to the .csv file containing parameters
    - SaveParameters
    - LoadParameters
- Code for tuning parameters using the [Texel tuning method](https://chessprogramming.org/Texel%27s_Tuning_Method) with [hill climbing](https://en.wikipedia.org/wiki/Hill_climbing) and [SPSA](https://chessprogramming.org/SPSA). Whether or not it works is debatable, I had not had much success with it. 

## [0.3.4] - 2026-08-09

### Added
- Evaluation: small king safety evaluation, pawn shield.

## [0.3.3] - 2026-08-08

### Added
- Evaluation: passed, isolated, doubled, tripled, protected and connected pawns.

### Fixed
- Internally saving the en passant target square even if there is no piece that can do the capture. Fixes a rare bug where 3-fold repetition is not found.

## [0.3.2] - 2026-08-07

### Added
- Evaluation: Piece mobility.
- Evaluation: Small bonuses for tempo and having a bishop pair.

## [0.3.1] - 2026-08-07

### Added
- Game phase calculation for evaluation. Computed by counting material and rescaled to [0, 1024].

### Changed
- Tapered eval, with values for midgame and endgame that are interpolated between using the phase value.

## [0.3.0] - 2026-08-07

### Added
- TT aging mechanism. Entries encountered during the current search get refreshes (generation variable = current generation). Older entries gradually lose importance according to their age; Replacement based on depth is now: ``new_depth > old_depth - age_difference``.

### Fixed
- TT is no longer cleared between moves of the same game.

## [0.2.1] - 2026-08-05

### Fixed
- Search now considers draw by 50-move rule.
- PV computed correctly from the TT in case of 3-fold repetition; it no longer repeats until max size is achieved. 
## [0.2.0] - 2026-08-04

### Added
- Move Ordering: MVV-LVA scoring: Moves are now sorted as follows:
    - TT move
    - Promotions to Q
    - Favourable *captures* (in the sense that the attacker is less valuable than the victim)
    - Equal captures
    - Underpromotions
    - Quiet moves
    - Losing captures

### Changed
- Move Picking: During the search moves are selected incrementally instead of sorting the complete move list. This has a larger asymptotic complexity, however, in practice, only a handful of moves are examined, thus being faster.

## [0.1.0] - 2026-08-03

### Added 
- Bitboard based board representation.
- Legal move generation using magic bitboards for sliding pieces.
- Make, Unmake move support.
- Iterative-deepening Principal Variation Search. 
- Quiescence Search.
- Zobrist hashing.
- Transposition Table.
- Detection of 3-fold repetition. A 2-fold repetition that is fully inside the search tree is scored as 0.
- Extremely simple move ordering, TT move first.
- Evaluation based on material evaluation and piece-square tables.
- UCI protocol support
- Minimal test suite, including a perft test.
- Perft debug utility for comparison with Stockfish.
