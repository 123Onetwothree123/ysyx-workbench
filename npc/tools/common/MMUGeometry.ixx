// Single source of truth for the standard RISC-V MMU geometries.
//
// Sv32/Sv39/Sv48 are identified by a small, fixed set of fields: XLEN,
// page-table levels, PTE width, page size, page-table page size and PTE
// format name.  build_dtb (DTB "mmu-type" string) and KconfigContract
// (independent field-by-field validation) share this derivation so the two
// can never disagree about what "standard" means.
//
// Keep this module in sync with the Python mirror
// npc/tools/ParamGen/mmu_geometry.py.  ParamGen's selftest parses this
// module and fails if the canonical tuples drift.

export module npc.MMUGeometry;

import std;

export namespace npc::MMUGeometry {

// A concrete MMU geometry as projected from Kconfig.
struct Geometry {
    std::uint64_t XLEN = 0;
    std::uint64_t Levels = 0;
    std::uint64_t PTESize = 0;        // bytes per PTE
    std::uint64_t PageSize = 0;       // bytes per page
    std::uint64_t PageTableSize = 0;  // bytes per page-table page
    std::string_view PTEFormat;       // riscv32 / riscv64 / custom
};

// Canonical standard families.  These are the only geometries that may be
// advertised as a standard Linux mmu-type.
inline constexpr Geometry kSv32{32, 2, 4, 4096, 4096, "riscv32"};
inline constexpr Geometry kSv39{64, 3, 8, 4096, 4096, "riscv64"};
inline constexpr Geometry kSv48{64, 4, 8, 4096, 4096, "riscv64"};

enum class Family { Sv32, Sv39, Sv48 };

constexpr bool SameGeometry(const Geometry &Left, const Geometry &Right)
{
    return Left.XLEN == Right.XLEN && Left.Levels == Right.Levels &&
           Left.PTESize == Right.PTESize &&
           Left.PageSize == Right.PageSize &&
           Left.PageTableSize == Right.PageTableSize &&
           Left.PTEFormat == Right.PTEFormat;
}

constexpr bool IsStandardSv32(const Geometry &Value)
{
    return SameGeometry(Value, kSv32);
}

constexpr bool IsStandardSv39(const Geometry &Value)
{
    return SameGeometry(Value, kSv39);
}

constexpr bool IsStandardSv48(const Geometry &Value)
{
    return SameGeometry(Value, kSv48);
}

constexpr const Geometry &GeometryFor(Family Value)
{
    switch (Value) {
    case Family::Sv32:
        return kSv32;
    case Family::Sv39:
        return kSv39;
    case Family::Sv48:
        return kSv48;
    }
    return kSv39;
}

constexpr std::string_view MMUTypeString(Family Value)
{
    switch (Value) {
    case Family::Sv32:
        return "riscv,sv32";
    case Family::Sv39:
        return "riscv,sv39";
    case Family::Sv48:
        return "riscv,sv48";
    }
    return {};
}

constexpr std::optional<Family> StandardFamily(const Geometry &Value)
{
    if (IsStandardSv32(Value))
        return Family::Sv32;
    if (IsStandardSv39(Value))
        return Family::Sv39;
    if (IsStandardSv48(Value))
        return Family::Sv48;
    return std::nullopt;
}

// Empty string means the geometry is not a standard Sv32/Sv39/Sv48 family.
inline std::string MMUTypeString(const Geometry &Value)
{
    const auto Selected = StandardFamily(Value);
    return Selected ? std::string{MMUTypeString(*Selected)} : std::string{};
}

// XLEN-derived defaults for consumers that only have an XLEN (for example a
// partial .config).  RV32 defaults to Sv32, RV64 to Sv39.  Callers remain
// responsible for rejecting XLEN values other than 32/64.
constexpr Geometry DefaultGeometry(std::uint64_t XLEN)
{
    return XLEN == 32 ? kSv32 : kSv39;
}

struct StandardMMU {
    Family Kind = Family::Sv32;

    static constexpr std::optional<StandardMMU> From(const Geometry &Value)
    {
        const auto Selected = StandardFamily(Value);
        if (!Selected)
            return std::nullopt;
        return StandardMMU{*Selected};
    }

    static constexpr std::optional<StandardMMU>
    From(std::uint64_t XLEN, std::uint64_t Levels, std::uint64_t PTESize,
         std::uint64_t PageSize, std::uint64_t PageTableSize,
         std::string_view PTEFormat)
    {
        return From(Geometry{XLEN, Levels, PTESize, PageSize,
                             PageTableSize, PTEFormat});
    }

    constexpr std::string_view TypeString() const
    {
        return MMUTypeString(Kind);
    }

    constexpr Geometry GeometryOf() const { return GeometryFor(Kind); }
};

} // namespace npc::MMUGeometry
