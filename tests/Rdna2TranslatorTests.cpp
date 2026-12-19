// Hand-assembled RDNA2 code, one program per encoding family, translated to
// HLSL and compiled with DXC.
#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "Graphics/Rdna2Translator.h"
#include "Graphics/ShaderCompiler.h"
#include "Support/Rdna2Assembler.h"

using namespace OpenEra::Graphics;
using namespace OpenEra::Tests::Rdna2;

namespace
{
// Translates `code`, which must have a translation for every instruction, and
// compiles it if DXC is here.
HlslShader Translate(std::span<const uint32_t> code, ShaderStage stage, std::array<uint32_t, 3> group = {64, 1, 1})
{
    const auto hlsl = TranslateRdna2(code, {.Stage = stage, .ThreadGroup = group, .UserSgprs = 0});
    REQUIRE(hlsl);
    INFO(hlsl->Source);
    CHECK(hlsl->Unsupported.empty());
    if (ShaderCompilerAvailable())
    {
        const auto compiled = CompileHlsl(hlsl->Source, hlsl->Profile);
        INFO(compiled.Errors);
        CHECK_FALSE(compiled.Dxil.empty());
    }
    return *hlsl;
}

std::vector<uint32_t> Ended(Program program)
{
    program.Sopp("s_endpgm");
    return program.Words;
}
} // namespace

TEST_CASE("Scalar encodings translate", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Sop1("s_mov_b32", S(0), Int(3))
        .Sop1("s_not_b32", S(1), S(0))
        .Sop1("s_brev_b32", S(2), S(1))
        .Sop1("s_ff1_i32_b32", S(3), S(2))
        .Sop1("s_bcnt1_i32_b32", S(4), S(0))
        .Sop2("s_add_u32", S(5), S(0), S(1))
        .Sop2("s_addc_u32", S(6), S(0), S(1))
        .Sop2("s_lshr_b32", S(7), S(5), Int(2))
        .Sop2("s_bfe_u32", S(8), S(7), kLiteral)
        .Raw({0x0004'0002})
        .Sop2("s_and_b64", S(10), S(0), S(2))
        .Sop2("s_mul_i32", S(12), S(8), S(7))
        .Sopk("s_movk_i32", S(13), 0x1234)
        .Sopk("s_cmpk_eq_u32", S(13), 0x1234)
        .Sopk("s_addk_i32", S(13), 4)
        .Sopc("s_cmp_lg_u32", S(13), S(12))
        .Sop2("s_cselect_b32", S(14), S(13), S(12))
        .Sopp("s_waitcnt")
        .Sopp("s_nop");
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Profile == "cs_6_0");
    CHECK_FALSE(hlsl.Wave64);
}

TEST_CASE("Branches translate", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Sop1("s_mov_b32", S(0), Int(0));
    const size_t loop = program.Words.size();
    program.Sop2("s_add_u32", S(0), S(0), Int(1)).Sopc("s_cmp_lt_u32", S(0), Int(4));
    program.Sopp("s_cbranch_scc1", program.BranchTo(loop));
    program.Sopp("s_cbranch_execz", program.BranchTo(program.Words.size() + 2));
    program.Vop1("v_mov_b32", 0, S(0));
    program.Sopp("s_branch", program.BranchTo(program.Words.size() + 1));
    std::ignore = Translate(Ended(program), ShaderStage::Compute);
}

TEST_CASE("Vector encodings translate", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Vop1("v_mov_b32", 3, kHalf)
        .Vop1("v_cvt_f32_u32", 4, V(0))
        .Vop1("v_rsq_f32", 5, V(4))
        .Vop1("v_readfirstlane_b32", 6, V(0))
        .Vop2("v_add_nc_u32", 7, Int(1), V(0))
        .Vop2("v_mul_f32", 8, V(3), V(4))
        .Vop2("v_fmac_f32", 8, kTwo, V(5))
        .Vop2("v_madak_f32", 9, V(8), V(3))
        .Raw({0x4000'0000})
        .Vopc("v_cmp_lt_u32", Int(3), V(0))
        .Vop2("v_cndmask_b32", 10, V(3), V(8))
        .Vopc("v_cmpx_gt_u32", Int(60), V(0))
        .Vop3("v_mad_u32_u24", 11, V(0), V(7), Int(5))
        .Vop3("v_bfe_u32", 12, V(11), Int(4), Int(8))
        .Vop3("v_min3_f32", 13, V(3), V(8), V(9), {.Abs = 1, .Neg = 2, .Clamp = true, .Omod = 1})
        .Vop3("v_mul_lo_u32", 14, V(11), V(12))
        .Vop3("v_cvt_f32_i32", 18, V(0), 0, 0, {.Omod = 1}) // A conversion with an output modifier.
        .Vop3("v_mbcnt_lo_u32_b32", 15, kMinusOne, Int(0))
        .Vop3("v_cmp_lt_u32", S(20), V(0), Int(8))
        .Vop3p("v_pk_fma_f16", 16, V(3), V(3), V(3), 0, 3)
        .Vop3p("v_fma_mix_f32", 17, V(3), V(8), V(9), 1, 1);
    std::ignore = Translate(Ended(program), ShaderStage::Compute);
}

TEST_CASE("Compute shaders share LDS and wait at barriers", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Vop2("v_lshlrev_b32", 1, Int(2), V(0))
        .Ds("ds_write_b32", 0, 1, 0, 0)
        .Sopp("s_waitcnt")
        .Sopp("s_barrier")
        .Ds("ds_read_b32", 2, 1, 0, 0, 4)
        .Ds("ds_add_u32", 0, 1, 2, 0)
        .Ds("ds_max_i32", 0, 1, 0, 0)
        .Ds("ds_min_rtn_i32", 4, 1, 0, 0)
        .Ds("ds_read_u16_d16_hi", 5, 1, 0, 0, 2)
        .Ds("ds_write_b16_d16_hi", 0, 1, 5, 0)
        .Ds("ds_swizzle_b32", 3, 2, 0, 0, 0x1F, 0x04);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute, {8, 8, 1});
    CHECK(hlsl.Source.find("[numthreads(8, 8, 1)]") != std::string::npos);
    CHECK(hlsl.Source.find("groupshared") != std::string::npos);
    CHECK(hlsl.Source.find("GroupMemoryBarrierWithGroupSync") != std::string::npos);
}

TEST_CASE("DS_ADD_RTN_F32 atomically adds an LDS float and returns the old bits", "[graphics][shaders][rdna2]")
{
    Program program;
    // DS address/data/destination fields are 8-bit VGPR indices, not VOP source
    // codes.
    program.Ds("ds_add_rtn_f32", 4, 1, 2, 0, 12);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Source.find("asfloat(seen) + asfloat(v2)") != std::string::npos);
    CHECK(hlsl.Source.find("InterlockedCompareExchange") != std::string::npos);
    CHECK(hlsl.Source.find("v4 = (act) ? (o) : v4;") != std::string::npos);
}

TEST_CASE("DS_WRAP_RTN_B32 atomically wraps a ring-buffer index and returns "
          "the old value",
          "[graphics][shaders][rdna2]")
{
    Program program;
    // DS address/data/destination fields are 8-bit VGPR indices, not VOP source
    // codes.
    program.Ds("ds_wrap_rtn_b32", 4, 1, 2, 3, 16);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Source.find("InterlockedCompareExchange") != std::string::npos);
    CHECK(hlsl.Source.find("seen >= v2 ? seen - v2 : seen + v3") != std::string::npos);
    CHECK(hlsl.Source.find("v4 = (act) ? (o) : v4;") != std::string::npos);
}

TEST_CASE("DS_PERMUTE_B32 scatters active sources within a 32-lane wave", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_permute_b32", 4, 1, 2, 0, 4);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Source.find("[unroll] for (uint sourceIndex = 0u; sourceIndex < "
                           "32u; ++sourceIndex)") != std::string::npos);
    CHECK(hlsl.Source.find("sourceLane < 32u ? ReadLane(exec_lo, sourceLane) : "
                           "ReadLane(exec_hi, sourceLane)") != std::string::npos);
    CHECK(hlsl.Source.find("targetLane == (g_lane & 31u)") != std::string::npos);
    CHECK(hlsl.Source.find("v4 = (act) ? (permuteResult) : v4;") != std::string::npos);
}

TEST_CASE("DS_PERMUTE_B32 and DS_BPERMUTE_B32 stay inside each wave64 half", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Sop1("s_and_saveexec_b64", S(0), kVccLo)
        .Ds("ds_permute_b32", 4, 1, 2, 0, 4)
        .Ds("ds_bpermute_b32", 5, 1, 2, 0, 4);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Wave64);
    CHECK(hlsl.Source.find("(g_lane & ~31u)") != std::string::npos);
    CHECK(hlsl.Source.find("((v1 + 4u) >> 2u) & 31u") != std::string::npos);
}

TEST_CASE("LDS byte and signed short accesses preserve neighbouring bytes", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_read_u8", 3, 1, 0, 0, 1)
        .Ds("ds_read_i8", 4, 1, 0, 0, 2)
        .Ds("ds_read_i16", 5, 1, 0, 0, 2)
        .Ds("ds_write_b8", 0, 1, 2, 0, 3);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Source.find("& 3u") != std::string::npos);
    CHECK(hlsl.Source.find("<< 24u) >> 24") != std::string::npos);
    CHECK(hlsl.Source.find("<< 16u) >> 16") != std::string::npos);
    CHECK(hlsl.Source.find("InterlockedCompareExchange") != std::string::npos);
    CHECK(hlsl.Source.find("v2 & 0xFFu") != std::string::npos);
}

TEST_CASE("LDS D16 subword accesses preserve the untouched VGPR half", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_read_u8_d16", 3, 1, 0, 0, 0)
        .Ds("ds_read_u8_d16_hi", 4, 1, 0, 0, 1)
        .Ds("ds_read_i8_d16", 5, 1, 0, 0, 2)
        .Ds("ds_read_i8_d16_hi", 6, 1, 0, 0, 3)
        .Ds("ds_read_u16_d16", 7, 1, 0, 0, 2)
        .Ds("ds_read_u16_d16_hi", 8, 1, 0, 0, 2)
        .Ds("ds_write_b8_d16_hi", 0, 1, 2, 0, 3);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Source.find("(v3 & 0xFFFF0000u)") != std::string::npos);
    CHECK(hlsl.Source.find("(v4 & 0xFFFFu)") != std::string::npos);
    CHECK(hlsl.Source.find("(v5 & 0xFFFF0000u)") != std::string::npos);
    CHECK(hlsl.Source.find("(v6 & 0xFFFFu)") != std::string::npos);
    CHECK(hlsl.Source.find("((v6 & 0xFFFFu) |") != std::string::npos);
    CHECK(hlsl.Source.find("(v7 & 0xFFFF0000u)") != std::string::npos);
    CHECK(hlsl.Source.find("(v8 & 0xFFFFu)") != std::string::npos);
    CHECK(hlsl.Source.find("(v2 >> 16u)") != std::string::npos);
}

TEST_CASE("Unsigned LDS counter atomics write VDST only for RTN opcodes", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_nop", 0, 0, 0, 0, 0)
        .Ds("ds_sub_rtn_u32", 3, 1, 2, 0, 0)
        .Ds("ds_sub_u32", 13, 1, 2, 0, 4)
        .Ds("ds_rsub_rtn_u32", 4, 1, 2, 0, 8)
        .Ds("ds_rsub_u32", 14, 1, 2, 0, 12)
        .Ds("ds_inc_rtn_u32", 5, 1, 2, 0, 16)
        .Ds("ds_inc_u32", 15, 1, 2, 0, 20)
        .Ds("ds_dec_rtn_u32", 6, 1, 2, 0, 24)
        .Ds("ds_dec_u32", 16, 1, 2, 0, 28);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Source.find("InterlockedAdd") != std::string::npos);
    CHECK(hlsl.Source.find("0u - v2") != std::string::npos);
    CHECK(hlsl.Source.find("uint next = (v2 - seen);") != std::string::npos);
    CHECK(hlsl.Source.find("seen >= v2 ? 0u : seen + 1u") != std::string::npos);
    CHECK(hlsl.Source.find("seen == 0u || seen > v2 ? v2 : seen - 1u") != std::string::npos);
    CHECK(hlsl.Source.find("v3 = (act) ? (o) : v3;") != std::string::npos);
    CHECK(hlsl.Source.find("v4 = (act) ? (o) : v4;") != std::string::npos);
    CHECK(hlsl.Source.find("v5 = (act) ? (o) : v5;") != std::string::npos);
    CHECK(hlsl.Source.find("v6 = (act) ? (o) : v6;") != std::string::npos);
    CHECK(hlsl.Source.find("v13 = (act) ? (o) : v13;") == std::string::npos);
    CHECK(hlsl.Source.find("v14 = (act) ? (o) : v14;") == std::string::npos);
    CHECK(hlsl.Source.find("v15 = (act) ? (o) : v15;") == std::string::npos);
    CHECK(hlsl.Source.find("v16 = (act) ? (o) : v16;") == std::string::npos);
    CHECK(hlsl.Source.find("InterlockedCompareExchange") != std::string::npos);
}

TEST_CASE("VOP3 cmpx writes EXEC instead of its encoded vector destination", "[graphics][shaders][rdna2]")
{
    // Belobug's VIctory audit identified VOP3 compares incorrectly reporting
    // the encoded Vdst as their result register. RDNA2 v_cmpx writes EXEC;
    // the low destination bits are not an ordinary VGPR or SGPR destination.
    Program wave32;
    wave32.Vop3("v_cmpx_lt_u32", S(20), V(0), V(1)).Vop1("v_mov_b32", 2, kOne);
    const auto hlsl32 = Translate(Ended(wave32), ShaderStage::Compute);
    CHECK(hlsl32.Source.find("exec_lo = Ballot(act && (a < b)).x;") != std::string::npos);
    CHECK(hlsl32.Source.find("s20 = Ballot") == std::string::npos);
    CHECK(hlsl32.Source.find("v2 = (act) ?") != std::string::npos);

    Program wave64;
    wave64.Sop1("s_and_saveexec_b64", S(0), kVccLo).Vop3("v_cmpx_lt_u32", S(20), V(0), V(1)).Vop1("v_mov_b32", 2, kOne);
    const auto hlsl64 = Translate(Ended(wave64), ShaderStage::Compute);
    CHECK(hlsl64.Wave64);
    CHECK(hlsl64.Source.find("uint2 m = Ballot(act && (a < b));") != std::string::npos);
    CHECK(hlsl64.Source.find("exec_lo = m.x;") != std::string::npos);
    CHECK(hlsl64.Source.find("exec_hi = m.y;") != std::string::npos);
    CHECK(hlsl64.Source.find("s20 = Ballot") == std::string::npos);
    CHECK(hlsl64.Source.find("v2 = (act) ?") != std::string::npos);
}

TEST_CASE("DS assembler rejects VOP-encoded register operands", "[graphics][shaders][rdna2]")
{
    Program valid;
    CHECK_NOTHROW(valid.Ds("ds_write_b32", 0, 1, 2, 0));

    Program invalidAddress;
    CHECK_THROWS_AS(invalidAddress.Ds("ds_write_b32", 0, V(1), 2, 0), std::invalid_argument);

    Program invalidData;
    CHECK_THROWS_AS(invalidData.Ds("ds_write_b32", 0, 1, V(2), 0), std::invalid_argument);

    Program invalidOffset;
    CHECK_THROWS_AS(invalidOffset.Ds("ds_write_b32", 0, 1, 2, 0, 0x100), std::invalid_argument);
}

TEST_CASE("DS masked OR writes VDST only for the RTN encoding", "[graphics][shaders][rdna2]")
{
    Program program;
    // DS address/data fields are raw 8-bit VGPR indices, unlike VOP source codes.
    program.Ds("ds_mskor_b32", 16, 1, 2, 3, 4).Ds("ds_mskor_rtn_b32", 5, 1, 6, 7, 8);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute, {8, 1, 1});

    CHECK(hlsl.Source.find("InterlockedCompareExchange") != std::string::npos);
    CHECK(hlsl.Source.find("(seen & ~v2) | v3") != std::string::npos);
    CHECK(hlsl.Source.find("(seen & ~v6) | v7") != std::string::npos);
    CHECK(hlsl.Source.find("v5 = (act) ? (o) : v5;") != std::string::npos);
    CHECK(hlsl.Source.find("v16 = (act) ? (o) : v16;") == std::string::npos);
}

TEST_CASE("Generic LDS atomics write VDST only for RTN opcodes", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_add_u32", 20, 1, 2, 0, 4).Ds("ds_add_rtn_u32", 21, 1, 3, 0, 8);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute, {8, 1, 1});

    CHECK(hlsl.Source.find("v20 = (act) ? (o) : v20;") == std::string::npos);
    CHECK(hlsl.Source.find("v21 = (act) ? (o) : v21;") != std::string::npos);
}

TEST_CASE("DS compare-store writes VDST only for the RTN encoding", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_cmpst_b32", 16, 1, 2, 3, 4).Ds("ds_cmpst_rtn_b32", 7, 1, 4, 5, 8);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute, {8, 1, 1});

    CHECK(hlsl.Source.find("InterlockedCompareExchange") != std::string::npos);
    CHECK(hlsl.Source.find("v16 = (act) ? (o) : v16;") == std::string::npos);
    CHECK(hlsl.Source.find("v7 = (act) ? (o) : v7;") != std::string::npos);
    CHECK(hlsl.Source.find(", v4, v5, o)") != std::string::npos);
    CHECK(hlsl.Source.find(", v2, v3, o)") != std::string::npos);
}

TEST_CASE("Subword LDS stores use atomic masked updates", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_write_b8", 0, 1, 2, 0, 1).Ds("ds_write_b16", 0, 3, 4, 0, 2).Ds("ds_write_b16_d16_hi", 0, 5, 6, 0, 6);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute, {8, 1, 1});

    CHECK(hlsl.Source.find("uint mask = (0xFFu << s)") != std::string::npos);
    CHECK(hlsl.Source.find("uint mask = (0xFFFFu << s)") != std::string::npos);
    CHECK(hlsl.Source.find("(seen & ~mask) | data") != std::string::npos);
    CHECK(hlsl.Source.find("InterlockedCompareExchange") != std::string::npos);
    CHECK(hlsl.Source.find("InterlockedAnd") == std::string::npos);
    CHECK(hlsl.Source.find("InterlockedOr") == std::string::npos);
    CHECK(hlsl.Source.find("(v6 >> 16)") != std::string::npos);
    CHECK(hlsl.Source.find("uint data = (v4 & 0xFFFFu) << s") != std::string::npos);
    CHECK(hlsl.Source.find("uint data = (v2 & 0xFFu) << s") != std::string::npos);
}

TEST_CASE("Narrow LDS reads extend and mask byte and halfword results", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_read_u8", 1, 2, 0, 0, 1)
        .Ds("ds_read_i8", 2, 2, 0, 0, 2)
        .Ds("ds_read_u16", 3, 2, 0, 0, 4)
        .Ds("ds_read_i16", 4, 2, 0, 0, 6)
        .Ds("ds_read_u8_d16", 5, 2, 0, 0, 0)
        .Ds("ds_read_i8_d16", 6, 2, 0, 0, 1)
        .Ds("ds_read_u16_d16", 7, 2, 0, 0, 2)
        .Ds("ds_read_u8_d16_hi", 8, 2, 0, 0, 3)
        .Ds("ds_read_i8_d16_hi", 9, 2, 0, 0, 0)
        .Ds("ds_read_u16_d16_hi", 10, 2, 0, 0, 2);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute, {8, 1, 1});

    CHECK(hlsl.Source.find("uint(int(") != std::string::npos);
    CHECK(hlsl.Source.find("0xFFu") != std::string::npos);
    CHECK(hlsl.Source.find("0xFFFFu") != std::string::npos);
    CHECK(hlsl.Source.find("0xFFFF0000u") != std::string::npos);
    CHECK(hlsl.Source.find("<< 16u") != std::string::npos);
    CHECK(hlsl.Source.find("v5 & 0xFFFF0000u") != std::string::npos);
    CHECK(hlsl.Source.find("v8 & 0xFFFFu") != std::string::npos);
    CHECK(hlsl.Source.find("g_lds[((v2 +") != std::string::npos);
}

TEST_CASE("DS unsigned subtraction writes VDST only for the RTN encoding", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_sub_u32", 3, 1, 2, 0, 4).Ds("ds_sub_rtn_u32", 4, 1, 5, 0, 8);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute, {8, 1, 1});

    CHECK(hlsl.Source.find("InterlockedAdd") != std::string::npos);
    CHECK(hlsl.Source.find("0u - v2") != std::string::npos);
    CHECK(hlsl.Source.find("0u - v5") != std::string::npos);
    CHECK(hlsl.Source.find("v4 = (act) ? (o) : v4;") != std::string::npos);
    CHECK(hlsl.Source.find("v3 = (act) ? (o) : v3;") == std::string::npos);
}

TEST_CASE("Legacy LDS reverse-subtract increment and decrement return old "
          "values only for RTN opcodes",
          "[graphics][shaders][rdna2]")
{
    Program program;
    program.Ds("ds_rsub_u32", 3, 1, 2, 0, 4)
        .Ds("ds_inc_u32", 4, 1, 5, 0, 8)
        .Ds("ds_dec_u32", 5, 1, 6, 0, 12)
        .Ds("ds_rsub_rtn_u32", 7, 1, 8, 0, 16)
        .Ds("ds_inc_rtn_u32", 9, 1, 10, 0, 20)
        .Ds("ds_dec_rtn_u32", 11, 1, 12, 0, 24);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute, {8, 1, 1});

    CHECK(hlsl.Source.find("(v2 - seen)") != std::string::npos);
    CHECK(hlsl.Source.find("(seen >= v5 ? 0u : seen + 1u)") != std::string::npos);
    CHECK(hlsl.Source.find("seen == 0u || seen > v6 ? v6 : seen - 1u") != std::string::npos);
    CHECK(hlsl.Source.find("InterlockedCompareExchange") != std::string::npos);

    // GFX10 base encodings have no destination operand; only *_rtn_* publish the
    // old value.
    CHECK(hlsl.Source.find("v3 = (act) ? (o) : v3;") == std::string::npos);
    CHECK(hlsl.Source.find("v4 = (act) ? (o) : v4;") == std::string::npos);
    CHECK(hlsl.Source.find("v5 = (act) ? (o) : v5;") == std::string::npos);

    CHECK(hlsl.Source.find("(v8 - seen)") != std::string::npos);
    CHECK(hlsl.Source.find("(seen >= v10 ? 0u : seen + 1u)") != std::string::npos);
    CHECK(hlsl.Source.find("seen == 0u || seen > v12 ? v12 : seen - 1u") != std::string::npos);
    CHECK(hlsl.Source.find("v7 = (act) ? (o) : v7;") != std::string::npos);
    CHECK(hlsl.Source.find("v9 = (act) ? (o) : v9;") != std::string::npos);
    CHECK(hlsl.Source.find("v11 = (act) ? (o) : v11;") != std::string::npos);
    CHECK(hlsl.Source.find("g_lds[((v1 + 4u)") != std::string::npos);
}

TEST_CASE("Vertex and pixel interfaces translate", "[graphics][shaders][rdna2]")
{
    const auto vertex = Translate(FullScreenVertexShader(), ShaderStage::Vertex);
    CHECK(vertex.Profile == "vs_6_0");
    CHECK(vertex.Source.find("SV_Position") != std::string::npos);

    Program pixel;
    pixel.Interp("v_interp_p1_f32", 2, V(0), 0, 0)
        .Interp("v_interp_p2_f32", 2, V(1), 0, 0)
        .Interp("v_interp_mov_f32", 3, V(2), 0, 1)
        .Vop1("v_mov_b32", 4, kOne)
        .Vop1("v_mov_b32", 5, kOne)
        .Export(0, 2);
    const auto hlsl = Translate(Ended(pixel), ShaderStage::Pixel);
    CHECK(hlsl.Profile == "ps_6_0");
    CHECK(hlsl.Source.find("SV_Target0") != std::string::npos);
}

TEST_CASE("Wave64 code is told from wave32", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Vopc("v_cmp_lt_u32", Int(3), V(0)).Sop1("s_and_saveexec_b64", S(0), kVccLo).Vop1("v_mov_b32", 1, kOne);
    CHECK(Translate(Ended(program), ShaderStage::Compute).Wave64);
}

TEST_CASE("Wave32 shader semantics are partitioned across a wider host wave", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Vop1("v_readfirstlane_b32", 1, V(0));
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK_FALSE(hlsl.Wave64);
    CHECK(hlsl.Source.find("#define WAVE64 0") != std::string::npos);
    CHECK(hlsl.Source.find("#define WAVE 32u") != std::string::npos);

    // WaveGetLaneIndex is the physical host-wave index. The translator maps
    // each 32-lane native wave into its own logical subwave when the host wave
    // is wider, and selects the matching 32-bit ballot word.
    CHECK(hlsl.Source.find("g_lane = hostLane & 31u;") != std::string::npos);
    CHECK(hlsl.Source.find("g_wave = hostLane / 32u;") != std::string::npos);
    CHECK(hlsl.Source.find("g_wave == 0u ? b.x : g_wave == 1u ? b.y") != std::string::npos);
    CHECK(hlsl.Source.find("g_wave * WAVE + (i & (WAVE - 1u))") != std::string::npos);
}

TEST_CASE("A wave64 mask with no register after its destination is unsupported", "[graphics][shaders][rdna2]")
{
    // m0 has no register pair, so a wave64 compare can't write its mask there.
    constexpr uint32_t kM0 = 124;
    Program program;
    program.Sop1("s_and_saveexec_b64", S(0), kVccLo).Vop3("v_cmp_lt_u32", kM0, Int(3), V(0));
    const auto code = Ended(program);
    const auto hlsl = TranslateRdna2(code, {.Stage = ShaderStage::Compute, .ThreadGroup = {64, 1, 1}, .UserSgprs = 0});
    REQUIRE(hlsl);
    CHECK(hlsl->Wave64);
    CHECK(hlsl->Unsupported == std::vector<std::string>{"mask destination 124"});
}

TEST_CASE("Scalar, buffer and global memory instructions translate", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Smem("s_load_dwordx8", 8, 0, 0x40)
        .Smem("s_load_dwordx16", 16, 2, 0)
        .Smem("s_buffer_load_dword", 32, 8, 4)
        .Smem("s_buffer_load_dwordx2", 34, 8, 8)
        .Sopp("s_waitcnt")
        .Mubuf("buffer_load_dwordx4", 4, 0, 8, 16)
        .Mubuf("buffer_load_dwordx3", 4, 0, 8, 0, true)
        .Mubuf("buffer_load_sbyte", 8, 0, 8, 1)
        .Mubuf("buffer_load_ushort", 9, 0, 8, 2)
        .Mubuf("buffer_store_dwordx2", 4, 0, 8, 0)
        .Mubuf("buffer_store_byte", 4, 0, 8, 3)
        .Mubuf("buffer_atomic_add", 10, 0, 8, 0, false, true)
        .Mubuf("buffer_atomic_cmpswap", 10, 0, 8, 0, false, true)
        .Mubuf("buffer_atomic_smax", 10, 0, 8, 0)
        .Global("global_load_dwordx2", 12, 0, 0, 0, 0xFFC)
        .Global("global_load_ubyte", 14, 0, 0, 0)
        .Global("global_store_short", 0, 0, 14, 0)
        .Global("global_atomic_umin", 15, 0, 14, 0)
        .Smem("s_dcache_inv", 0, 0, 0);
    const auto hlsl = Translate(Ended(program), ShaderStage::Compute);
    CHECK(hlsl.Source.find("g_memory") != std::string::npos);
}

TEST_CASE("User SGPRs come from user data and the group ID follows them", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Sop2("s_add_u32", S(0), S(1), S(5)).Sop2("s_add_u32", S(0), S(0), S(6));
    const auto hlsl = TranslateRdna2(
        Ended(program), {.Stage = ShaderStage::Compute, .ThreadGroup = {64, 1, 1}, .UserSgprs = 5, .GroupIds = 5});
    REQUIRE(hlsl);
    CHECK(hlsl->Source.find("s1 = MemLoad(userData + 4u);") != std::string::npos);
    CHECK(hlsl->Source.find("s5 = groupId.x;") != std::string::npos);
    CHECK(hlsl->Source.find("s6 = groupId.z;") != std::string::npos);
    CHECK(hlsl->Source.find("s5 = MemLoad") == std::string::npos);
}

TEST_CASE("Typed buffer loads and 64-bit atomics are recorded as unsupported", "[graphics][shaders][rdna2]")
{
    Program program;
    program.Mubuf("buffer_load_format_xyzw", 4, 0, 8, 0).Mubuf("buffer_atomic_add_x2", 4, 0, 8, 0);
    const auto hlsl = TranslateRdna2(Ended(program), {});
    REQUIRE(hlsl);
    CHECK(hlsl->Unsupported == std::vector<std::string>{"buffer_atomic_add_x2", "buffer_load_format_xyzw"});
}

TEST_CASE("Code that doesn't decode or end isn't translated", "[graphics][shaders][rdna2]")
{
    CHECK_FALSE(TranslateRdna2({}, {}));
    const std::array<uint32_t, 1> unended{0xBF80'0000};
    CHECK_FALSE(TranslateRdna2(unended, {}));
    // A VOP3 word with no second word.
    const std::array<uint32_t, 1> truncated{0xD501'0000};
    CHECK_FALSE(TranslateRdna2(truncated, {}));
}
