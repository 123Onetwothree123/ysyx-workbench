package ysyx_26030103.config

//部分积编码与乘法器结构正交。
sealed trait MULEncoding {
  def Name: String
}
object MULEncoding {
  case object Plain extends MULEncoding {
    val Name = "plain"
  }
  case object Booth extends MULEncoding {
    val Name = "booth"
  }
  def FromString(value: String): MULEncoding = {
    val table: Seq[(String, MULEncoding)] =
      Seq("plain" -> Plain, "booth" -> Booth)
    NameEnum.Select(
      value,
      table,
      other => s"这个乘法编码没有实现: $other"
    )
  }
}
