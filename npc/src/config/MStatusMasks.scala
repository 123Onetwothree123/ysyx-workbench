package ysyx_26030103.config

/** mstatus 字段名与掩码的唯一来源；字段名大写后用于 CSR_MSTATUS_<FIELD>_READ/WRITE。 */
object MStatusMasks {
  val fields: Seq[(String, BigInt)] = Seq(
    "mie" -> BigInt("00000008", 16), "mpie" -> BigInt("00000080", 16),
    "mpp" -> BigInt("00001800", 16), "sie" -> BigInt("00000002", 16),
    "spie" -> BigInt("00000020", 16), "spp" -> BigInt("00000100", 16),
    "mprv" -> BigInt("00020000", 16), "sum" -> BigInt("00040000", 16),
    "mxr" -> BigInt("00080000", 16), "tvm" -> BigInt("00100000", 16),
    "tw" -> BigInt("00200000", 16), "tsr" -> BigInt("00400000", 16)
  )
  // FS 只在 RISCV_F 下由 profile/CSR 补入；放进 fields 会改变默认读写掩码。
  val FsMask: BigInt = BigInt("00006000", 16)

  private val maskByName: Map[String, BigInt] = fields.toMap

  private def combine(names: String*): BigInt =
    names.iterator.map(maskByName).foldLeft(BigInt(0))(_ | _)

  val FieldMask: BigInt =
    fields.iterator.map(_._2).foldLeft(BigInt(0))(_ | _)
  val SOnlyFields: BigInt =
    combine("sie", "spie", "spp", "sum", "tvm", "tw", "tsr")
  val SumField: BigInt    = combine("sum")
  val MppMask: BigInt     = combine("mpp")
  val SppMask: BigInt     = combine("spp")
  val MprvMask: BigInt    = combine("mprv")
  val TrapMStatusClearMask: BigInt =
    combine("mie", "mpie", "mpp")
  val TrapSStatusClearMask: BigInt =
    combine("sie", "spie", "spp")
  val SstatusMask: BigInt =
    combine("sie", "spie", "spp", "sum", "mxr")
  val SstatusOwnMask: BigInt = SstatusMask & ~FsMask
  val ResetValue: BigInt     = combine("mpp")
}
