#ifndef LIGHTKNIGHT_PARAMS_H
#define LIGHTKNIGHT_PARAMS_H

#include <vector>
#include <string>
#include <types.h>

namespace lightknight::parameters {
    // Default engine params.
    // Engine data structure size params.
    const int kDefaultHashSizeMB = 256;
    const int kDefaultPawnHashSizeKB = 1024 * 4;
    const int kDefaultNKillerMoves = 2;

    // Delta pruning params.
    const int kDefaultDeltaPruningMargin = 200;
    const int kDefaultDeltaPruningPhaseCutoff = 4;

    // Futility pruning params.
    const int kDefaultFutilityPruningMargins[4] = {0, 150, 300, 450};

    // Null move pruning params.
    const int kDefaultNmpMarginSlope = 0;
    const int kDefaultNmpMarginIntercept = 0;

    // Late move reduction params.
    const double kDefaultLmrBaseQuiet = 0.75;
    const double kDefaultLmrDivisorQuiet = 2.71;
    const double kDefaultLmrBaseTactical = 0.75;
    const double kDefaultLmrDivisorTactical = 2.71;
    const int kDefaultLmrFullDepthMoves = 3; // How many moves to fully search before LMRs

    struct EvalParameters {
        int piece_values[2][5];
        int psqt[2][6][64];
        int mobility[2][5][28];
        int passed_pawns[2][64];
        int isolated_pawns[2][64];
        int protected_pawns[2][64];
        int connected_pawns[2][64];
        int doubled_pawns[2];
        int tripled_pawns[2];
        int king_pawn_shield[2][2];
        int tempo[2];
        int bishop_pair[2];

        // Constructor with default values.
        EvalParameters();
    };

    struct EngineParameters {
        EvalParameters eval = EvalParameters();

        int tt_size_mb;
        int pawn_hash_size_kb;
        int n_killer_moves;

        int delta_pruning_margin;
        int delta_pruning_phase_cutoff;
        int futility_pruning_margins[4];

        int nmp_margin_slope;
        int nmp_margin_intercept;

        double lmr_base_quiet;
        double lmr_divisor_quiet;
        double lmr_base_tactical;
        double lmr_divisor_tactical;
        int lmr_table_quiet[128][256]; // Precomputed depth reductions.
        int lmr_table_tactical[128][256]; 
        int lmr_full_depth_moves; // How many moves to fully search before LMRs
        
        // Constructor with default values.
        EngineParameters();
    };

    struct ParameterInfo {
        std::string name;
        int* value;
        bool tunable;
        int min;
        int max;
        double continuous_value; // Only for tuning
    
        ParameterInfo(
            std::string name,
            int* value,
            bool tunable,
            int min,
            int max
        )
            : name(std::move(name)),
            value(value),
            tunable(tunable),
            min(min),
            max(max),
            continuous_value(*value)
        {}
    };

    struct ParsedParameterName {
        std::string name;
        std::vector<int> indices;
    };

    std::vector<ParameterInfo> GetEvalParameterInfoList(const EngineParameters& params, bool strip_non_tunable = true);
    std::vector<ParameterInfo> GetParameterInfoList(const EngineParameters& params, bool strip_non_tunable = true);
    ParsedParameterName ParseParameterName(const std::string& param_name);
    
    void SaveParameters(const EngineParameters& params, const std::string& path);
    void LoadParameters(EngineParameters& params, const std::string& path);
} // namespace params

#endif // LIGHTKNIGHT_PARAMS_H