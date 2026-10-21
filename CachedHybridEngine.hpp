/**
 * @file CachedHybridEngine.hpp
 * @author Mohammed Umer
 * @brief High-performance Cached Hybrid Number-Theoretic Frequency Engine for RoPE
 * @license MIT
 */

#pragma once

#include <vector>
#include <cmath>
#include <stdexcept>

namespace exponential_sequence {

class CachedHybridSequenceEngine {
private:
    int dim;
    std::vector<float> precomputed_freqs;

public:
    /**
     * @brief Construct a new Cached Hybrid Sequence Engine
     * @param dimension Embedding dimension (must be an even integer)
     */
    explicit CachedHybridSequenceEngine(int dimension) : dim(dimension) {
        if (dim <= 0 || dim % 2 != 0) {
            throw std::invalid_argument("Dimension must be a positive even integer.");
        }
        
        precomputed_freqs.resize(dim / 2);
        
        // Heavy math is executed ONCE during initialization
        for (int i = 0; i < dim; i += 2) {
            int k = (i / 2) + 1; // 1-indexed step for sequence logic
            
            // 1. Step component: 5^ceil(k/3)
            float step_comp = std::pow(5.0f, std::ceil(k / 3.0f));
            
            // 2. Cyclic component: 45^(((k-1) mod 3) + 1)
            int mod_val = ((k - 1) % 3) + 1;
            float cyclic_comp = std::pow(45.0f, mod_val);
            
            // 3. Dynamic custom base driven by your sequence engine math
            float custom_base = step_comp * cyclic_comp;
            
            // 4. Closed-form decay: base^(-2i / dim)
            precomputed_freqs[i / 2] = 1.0f / std::pow(custom_base, (2.0f * i) / dim);
        }
    }

    /**
     * @brief Ultra-fast O(1) memory lookup during runtime
     * @param i Index along the dimension vector
     * @return float Hybrid frequency theta
     */
    inline float get_hybrid_theta(int i) const {
        return precomputed_freqs[i / 2];
    }

    /**
     * @brief Retrieve the full precomputed vector (for Python bindings)
     */
    const std::vector<float>& get_all_freqs() const {
        return precomputed_freqs;
    }

    /**
     * @brief Get configured dimension size
     */
    int get_dim() const {
        return dim;
    }
};

} // namespace exponential_sequence
