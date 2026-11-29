package ysyx_26030103.config

sealed trait MDUImpl {
  def Name: String
  def Implemented: Boolean
  def SupportsXLen(xlen: Int): Boolean = true
}

object MDUImpl {
  case object Standard extends MDUImpl {
    val Name = "standard"
    val Implemented = true
  }
  case object Rocket extends MDUImpl {
    val Name = "rocket"
    val Implemented = true
  }
  case object NutShell extends MDUImpl {
    val Name = "nutshell"
    val Implemented = true
  }
  case object Ibex extends MDUImpl {
    val Name = "ibex"
    val Implemented = true
    override def SupportsXLen(xlen: Int): Boolean = xlen == 32
  }
  case object Cve2 extends MDUImpl {
    val Name = "cve2"
    val Implemented = true
    override def SupportsXLen(xlen: Int): Boolean = xlen == 32
  }
  case object Cv32e40p extends MDUImpl {
    val Name = "cv32e40p"
    val Implemented = true
    override def SupportsXLen(xlen: Int): Boolean = xlen == 32
  }
  case object PicoRV32 extends MDUImpl {
    val Name = "picorv32"
    val Implemented = true
    override def SupportsXLen(xlen: Int): Boolean = xlen == 32
  }
  case object External extends MDUImpl {
    val Name = "external"
    val Implemented = false
  }

  val All: Seq[MDUImpl] =
    Seq(Standard, Rocket, NutShell, Ibex, Cve2, Cv32e40p, PicoRV32, External)

  def FromString(s: String): MDUImpl = {
    val table: Seq[(String, MDUImpl)] =
      Seq(
        "standard" -> Standard,
        "rocket" -> Rocket,
        "nutshell" -> NutShell,
        "ibex" -> Ibex,
        "cve2" -> Cve2,
        "cv32e40p" -> Cv32e40p,
        "picorv32" -> PicoRV32,
        "external" -> External
      )
    NameEnum.Select(
      s.trim.toLowerCase,
      table,
      other => s"未知 MDU_IMPL=$other；只允许 ${NameEnum.Names(table)}"
    )
  }
}
