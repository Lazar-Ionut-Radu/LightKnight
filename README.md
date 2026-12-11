# LightKnight

LightKnight is an open-source UCI chess engine written in C++ developed as a hobby project.

---

The first time I tried my hand at chess programming was during my second year in university, a homework project about making a crazyhouse chess engine. Back then, I managed to put together something functional, even if it was quite bad at its job. It turns out that browsing the [Chess Programming Wiki](https://chessprogramming.org/) was interesting enough for me to try again ~3 year later, this time hopefully stronger.

In the beginning, my goal was just to make something that can beat me at chess. It turned out I might've been too confident in my chess abilities, I got wiped out by a minimal set of features, so now I gotta see how far I can take it.

## Features
Here is a summary of what I have yet implemented, that covers both algorithms, heuristics, choises regarding LightKnight's ability to play chess, as well as the subset of supported UCI features,
a good summary of which can be found [here](https://gist.github.com/DOBRO/2592c6dad754ba67e6dcaec8c90165bf). There's also the changelog file for a more in depth look.

### The Engine Itself:
* <b>Board Representation:</b>
  * Bitboards
  * Zobrist hashing
  * Supports loading from FEN

* <b>Move Generation:</b>
  * Legal move generation
  * Magic bitboards for sliding pieces

* <b>Search:</b>
  * PVS: Principal Variation Search
  * Iterative Deepening
  * Quiescence Search
  * TT: Transposition Table
    * Aging mechanism
    * Replace when ``new_depth > old_depth - age_diff``
  * Deep Futility Pruning
  * Delta Pruning:
    * Disabled in late endgames 
  * Null Move Pruning
  * Late Move Reductions

* <b>Evaluation:</b>
  * Tapered eval: interpolates between midgame and endgame evals.
  * Material count
  * Piece mobility bonuses
  * Piece-square tables:
    * Piece positions
    * Passed pawns
    * Isolated pawns
    * Connected pawns
    * Defended pawns
  * Doubled / Tripled pawns penalty
  * King pawn shield bonuses
  * Tempo bonus
  * Bishop pair bonus

* <b>Move ordering:</b>
  * SEE, Static Exchange Evaluation and MVV-LVA (Most Valuable Victim - Least Valuable Attacker) for ordering captures
  * Killer Heuristic, by default 2 killer moves per ply. Search first killers at this depth then killers with -2 ply.
  * History Heuristic for ordering quiet moves. Not used in Quiescence search:
    * History bonus: ``depth*depth`` (when a quiet move causes a cutoff)
    * History penalty: ``-depth*depth / 2`` (when a cutoff happens, for the quiet moves searched beforehands)
  * Exact ordering:
    * TT move
    * Queen promotions (captures firsts)
    * Winning + Equal captures (sorted by SEE)
    * Underpromotions
    * Killer moves 
    * Losing captures (sorted by SEE)
    * Quiet moves (sorted by the history heuristic)
  * Quiescence exact ordering:
    * TT move
    * Queen promotions
    * Winning + Equal captures (sorted by MVV-LVA)
    * Underpromotions
    * Losing captures (MVV-LVA losing captures are reassested by SEE)
    * Quiet moves (blocking checks)

* <b>Time management:</b> ``base / 20 + inc / 2``

### UCI Protocol:
* <b>Supported Commands:</b>
  * Commands: ``uci``, ``isready``, ``setoption``, ``ucinewgame``, ``position``, ``go``, ``stop``, ``quit``
  * The ``position`` command supports both startpos and FEN + moves as parameters.
  * The ``go`` command supports the following options: `wtime`, `btime`, `winc`, `binc`, `movestogo`, `movetime`, `depth`, `infinite`
  
* <b>Supported Options:</b> 
  * ``ParameterFile <path>``: Specify the path to a parameter file. Default: ``params.csv``
  * ``SaveParameters``: Load engine parameters from the file specified by ``ParametersFile``
  * ``LoadParameters``: Save engine parameters to the file specified by ``ParametersFile``
  * ``Hash <int>``: Size of the Transposition Table, in MB. Default: ``256``

## Strength Progression

To get a sense of how well everything is coming together I'm keeping track of ELO changes between consecutive versions. I'm running SPRT tests with the help of the [fastchess](https://github.com/Disservin/fastchess) cli tool, using an [opening book](https://github.com/official-stockfish/books/blob/master/8moves_v3.pgn.zip) borrowed from Stockfish.

To make the results more tangible, here's a more intuitive way to put it:
- 100 ELO difference: ∼64% expected score for the higher-rated player
- 200 ELO difference: ∼76% expected score for the higher-rated player
- 300 ELO difference: ∼85% expected score for the higher-rated player
- 400 ELO difference: ∼91% expected score for the higher-rated player


| Version | Change summary | Time control | ELO diff | W / D / L |
|:----|:----|:----:|:----:|:----:|
| v0.1.0 | Initial release | - | - | - |
| v0.2.0 | MVV-LVA move ordering | 60+0.6 | 156.84 ± 27.07 | 249 / 131 / 62 |
| v0.3.0 | TT aging. TT retained between moves | 60+0.6 | 9.38 ± 13.46| 264 / 499 / 237 |
| v0.4.0 | Eval function additions | 60+0.6 | 113.08 ± 23.46| 232 / 209 / 71 |
| v0.4.1 | History heuristic | 60+0.6 | 63.83 ± 19.29 | 233 / 295 / 116 |
| v0.4.2 | Killer heuristic. Fixed History heuristic :) | 60+0.6 | 88.37 ± 21.67 | 199 / 224 / 75 |
| v0.4.3 | Pawn hash + other speed optimisations | 60+0.6 | 57.49 ± 18.55 | 270 / 326 / 148 |
| v0.4.4 | SEE capture ordering | 60+0.6 | 49.37 ± 17.13 | 230 / 405 / 123 |
| v0.5.0 | Delta pruning + Futility pruning + No TT cutoffs at depth 0 (losses ELO but necessary) | 60+0.6 | 58.3 ± 18.51 | 276 / 339 / 149 |
| v0.5.1 | Null move pruning | 60+0.6 | 114.92 ± 24.33 | 208 / 175 / 65 |
| v0.5.2 | Late move reductions | 60+0.6 | 65.49 ± 19.85 | 219 / 307 / 102 | 

## Known Issues
* <b><span style="color:green">[Solved in v0.3.3]</span></b> Zobrist Hashing and En Passant: Two positions being "the same" implies that the possibility of en passant capture is the same. My en passant square variable is being set whenever a pawn double move takes place, regardless of it being possible. That leads to extremely rare situations where a three-fold repetition is missed. It does also affect (most likely in no measurable way) some TT hits.
* Fastchess reports that PV continues after 50 move rule draw.
* Mate values are printed out in plies not moves.

## Compilation
Building mode is controlled by the ```MODE``` varible, which can be either ```debug``` or ```release```. Debug build retain assertions and debugging information, while release build include optimisation flags. Keep in mind that compiling the engine might take longer than expected because move generation for sliding pieces is precomputed, at compile time.

```python 
make                        # Build debug engine
make MODE=release           # Build release engine
make tests                  # Build debug tests
make test                   # Build and run debug tests
make MODE=release test      # Build and run release tests
make benchmark              # Run benchmarks with release optimizations
make clean                  # Remove all generated files
```

Debug and release executables are placed in ```build/debug``` and ```build/release``` respectively. 

Building using ```NATIVE=1``` compiles using the -march=native GCC flag to use instruction sets supported by the processor used. As such, builds using ```NATIVE=1``` may not run on different machines.

```bash
make NATIVE=1 MODE=release       # Compile engine
make NATIVE=1 benchmark     # Run benchmarks
```

## Helper Scripts
### Perft Debugger
A small utility for testing move generation. It counts the number of leaf nodes in the game tree at a certain depth, from a specified position and compares the result to stockfish, and prints them in a human readable form.

```bash
make perft-debug                                    # Build 
./build/debug/perft-debug "<fen>" <depth> <trace>   # Run perft debug script
```
Running with TRACE=0 prints the leaf-node counts broken down per move, while running with TRACE=1 prints the first discrepancy found and where it occurs. 

Example output:

```
> ./build/debug/perft-debug "6k1/R7/4p2p/5b2/3P2p1/1Q4P1/K1q5/8 w - - 0 1" 3 0

Move      LightKnight       Stockfish         Difference
------------------------------------------------------------
a2a1      653               653               0
a2a3      650               650               0
b3b2      526               526               0
b3c2      321               321               0
------------------------------------------------------------
LightKnight total: 2150
Stockfish total:   2150
Difference:        +0
Result:            MATCH

> ./build/debug/perft-debug "6k1/R7/4p2p/5b2/1Q1P2p1/4q1P1/K7/8 b - - 0 1" 4 1

Final discrepancy
Line:         <root> e3a3
Depth:        4
Move:         e3a3
LightKnight:  <missing>
Stockfish:    881
```
### Magics Generator

Small file that generates constants for the magic bitboards used in move generation. I was not bothered giving this one command line parameters as it is only used once, everything hardcoded in main. 

Nevertheless, it may be run using
```
make magics-gen
```

## Acknowledgements
I made use of the [ChessProgramming Wiki](https://www.chessprogramming.org/) as well as the [TalkChess Forum](https://talkchess.com/) extensively for researching aspects of chess engine development. You can find everything you need there. Also, [Sebastian Lague](https://www.youtube.com/c/SebastianLague) has a nice 2-part series on the subject which sparked my interest and is a great starting point.

I also use [fastchess](https://github.com/Disservin/fastchess) for SPRT testing and [Cute Chess GUI](https://github.com/cutechess/cutechess) whenever I want to challange the engine myself, or just to see how it plays against other engines I take from the [CCRL list](https://computerchess.org.uk/4040/index.html). 
