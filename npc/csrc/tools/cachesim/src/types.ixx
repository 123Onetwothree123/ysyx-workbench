export module types;
import std;
import XLEN;

// 机器字统一用 Addr。
export using Addr = Address;

export struct CacheConfig {
    unsigned block_size  = CACHE_BLOCK_SIZE;
    unsigned num_blocks  = CACHE_NUM_BLOCKS;
    unsigned ways        = CACHE_WAYS;
    unsigned repl_policy = CACHE_REPL_POLICY;
};

export struct SimStats {
    unsigned total           = 0;
    unsigned hits            = 0;
    unsigned miss_compulsory = 0;
    unsigned miss_capacity   = 0;
    unsigned miss_conflict   = 0;

    [[nodiscard]] auto misses() const -> unsigned {
        return miss_compulsory + miss_capacity + miss_conflict;
    }
};
