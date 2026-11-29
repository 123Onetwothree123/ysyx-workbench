package ysyx_26030103.exu

import _root_.ysyx_26030103.config.ysyx_26030103_MMUProfile
import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers

/** CSR 单表化的地址集合/权限/写掩码回归。
  *
  * `CSRAddressMap` 是 RTL 唯一的 CSR 地址来源；这里用配置层
  * `ImplementedCSRAddresses` 作为“旧口径 oracle”做等价性检查，防止
  * 表项漏掉某个配置矩阵里的 CSR。
  */
class ysyx_26030103_CSRAddressMapTest extends AnyFlatSpec with Matchers {
  private def Env(values: (String, String)*): String => Option[String] =
    values.toMap.get

  private def Addresses(
      Profile: ysyx_26030103_MMUProfile,
      XLEN: Int,
      UseF: Boolean,
      Zihpm: Boolean,
      Sscofpmf: Boolean
  ): Seq[Int] =
    ysyx_26030103_CSRAddressMap
      .entries(Profile, XLEN, UseF, Zihpm, Sscofpmf,
        _root_.ysyx_26030103.common.ysyx_26030103_PMUEventID.CounterCount)
      .map(_.Address)

  private def Expected(
      Profile: ysyx_26030103_MMUProfile,
      XLEN: Int,
      UseF: Boolean,
      Zihpm: Boolean,
      Sscofpmf: Boolean
  ): Seq[Int] =
    ysyx_26030103_MMUProfile
      .ImplementedCSRAddresses(XLEN, Profile, UseF, Zihpm, Sscofpmf,
        _root_.ysyx_26030103.common.ysyx_26030103_PMUEventID.CounterCount)
      .distinct
      .sorted

  private def Check(
      Name: String,
      Profile: ysyx_26030103_MMUProfile,
      XLEN: Int,
      UseF: Boolean,
      Zihpm: Boolean,
      Sscofpmf: Boolean
  ): Unit = {
    withClue(Name + ": ") {
      Addresses(Profile, XLEN, UseF, Zihpm, Sscofpmf).sorted should be(
        Expected(Profile, XLEN, UseF, Zihpm, Sscofpmf))
    }
  }

  "CSRAddressMap" should "与 RV32 默认实现集合一致" in {
    val P = ysyx_26030103_MMUProfile.fromEnv(Env(), xlen = 32)
    Check("rv32 default", P, 32, UseF = false, Zihpm = false,
      Sscofpmf = false)
    Check("rv32 F/PMU", P, 32, UseF = true, Zihpm = true,
      Sscofpmf = true)
  }

  it should "与 RV64 默认实现集合一致" in {
    val P = ysyx_26030103_MMUProfile.fromEnv(Env(), xlen = 64)
    Check("rv64 default", P, 64, UseF = false, Zihpm = false,
      Sscofpmf = false)
    Check("rv64 F/PMU", P, 64, UseF = true, Zihpm = true,
      Sscofpmf = true)
  }

  it should "与 M-only/M+U/S-only 配置一致" in {
    val MOnly = ysyx_26030103_MMUProfile.fromEnv(
      Env("HAS_S" -> "n", "HAS_U" -> "n", "HAS_MMU" -> "n"), xlen = 32)
    Check("m-only", MOnly, 32, UseF = false, Zihpm = false,
      Sscofpmf = false)
    val MPlusU = ysyx_26030103_MMUProfile.fromEnv(
      Env("HAS_S" -> "n", "HAS_U" -> "y", "HAS_MMU" -> "n"), xlen = 32)
    Check("m+u", MPlusU, 32, UseF = false, Zihpm = false,
      Sscofpmf = false)
    val SOnly = ysyx_26030103_MMUProfile.fromEnv(
      Env("HAS_S" -> "y", "HAS_U" -> "n"), xlen = 32)
    Check("s-only", SOnly, 32, UseF = false, Zihpm = false,
      Sscofpmf = false)
  }

  it should "与打开 PMP 的配置一致" in {
    val P = ysyx_26030103_MMUProfile.fromEnv(
      Env("HAS_PMP" -> "y", "PMP_ENTRIES" -> "16"), xlen = 64)
    Check("rv64 pmp", P, 64, UseF = true, Zihpm = true, Sscofpmf = true)
  }

  it should "保留 CSR 权限/只读/写掩码语义" in {
    val P = ysyx_26030103_MMUProfile.fromEnv(
      Env("CSR_MSTATUS_MPP_WRITE" -> "ignore"), xlen = 32)
    val Entries = ysyx_26030103_CSRAddressMap
      .entries(P, 32, UseF = true, PMUZihpm = false, PMUSscofpmf = false,
        CounterCount = 29)
      .map(entry => entry.Address -> entry)
      .toMap

    Entries(0x300).Privilege should be(3)
    Entries(0x100).Privilege should be(1)
    Entries(0x001).Privilege should be(0)
    Entries(0x001).Fcsr should be(true)
    Entries(0x001).PrivilegeExempt should be(true)
    Entries(0x001).ReadOnly should be(false)
    // 用户计数器是 U 级地址，但特权检查豁免；编码上仍然是只读。
    Entries(0xc00).Privilege should be(0)
    Entries(0xc00).UserCounter should be(true)
    Entries(0xc00).PrivilegeExempt should be(true)
    Entries(0xc00).ReadOnly should be(true)
    Entries(0xb00).ReadOnly should be(false)
    Entries(0x180).ReadOnly should be(false)
    // F 扩展的 FS 位必须并进 mstatus 写掩码，不能被 profile 默认掩码清掉。
    (Entries(0x300).WriteMask & BigInt("6000", 16)) should be(
      BigInt("6000", 16))
    Entries(0x180).WriteMask should be(
      BigInt(P.CSRSatpWriteMask) & BigInt("ffffffff", 16))
  }
}
