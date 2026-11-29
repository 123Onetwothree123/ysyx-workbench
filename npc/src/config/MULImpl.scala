package ysyx_26030103.config

//由Kconfig选择的乘法器结构。
sealed trait MULImpl {
  def Name: String
}
object MULImpl {
  case object ShiftAdd extends MULImpl {
    val Name = "shift_add"
  }
  case object Wallace extends MULImpl {
    val Name = "wallace"
  }
  case object Dadda extends MULImpl {
    val Name = "dadda"
  }
  def FromString(value: String): MULImpl = {
    val table: Seq[(String, MULImpl)] =
      Seq("shift_add" -> ShiftAdd, "wallace" -> Wallace, "dadda" -> Dadda)
    NameEnum.Select(
      value,
      table,
      other => s"这个乘法器没有实现: $other"
    )
  }
}
