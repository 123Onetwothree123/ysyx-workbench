package ysyx_26030103.config

// IDU 译码真值表使用的最小化算法。
sealed trait IDUDecodeMinimizer {
  def Name: String
}

object IDUDecodeMinimizer {
  case object QMC extends IDUDecodeMinimizer {
    val Name = "qmc"
  }
  case object Espresso extends IDUDecodeMinimizer {
    val Name = "espresso"
  }
  case object Auto extends IDUDecodeMinimizer {
    val Name = "auto"
  }
  case object None extends IDUDecodeMinimizer {
    val Name = "none"
  }
  case object Bdd extends IDUDecodeMinimizer {
    val Name = "bdd"
  }
  case object Sat extends IDUDecodeMinimizer {
    val Name = "sat"
  }

  val All: Seq[IDUDecodeMinimizer] =
    Seq(QMC, Espresso, Auto, None, Bdd, Sat)

  def FromString(value: String): IDUDecodeMinimizer = {
    val table: Seq[(String, IDUDecodeMinimizer)] =
      Seq(
        "qmc" -> QMC,
        "espresso" -> Espresso,
        "auto" -> Auto,
        "none" -> None,
        "bdd" -> Bdd,
        "sat" -> Sat
      )
    NameEnum.Select(
      value.trim.toLowerCase,
      table,
      other =>
        s"未知 IDU_DECODE_MINIMIZER=$other；只允许 " +
          NameEnum.Names(table)
    )
  }
}
