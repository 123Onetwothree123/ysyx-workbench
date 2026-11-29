package ysyx_26030103.exu
import chisel3._
import _root_.ysyx_26030103.config._
class StandardALU(
    override val config: NPCConfig = NPCConfig()
) extends ALU(config) with ALUCommonBackend {
  val adderUnit = Module(new ALUAdder(config))
  val subtractorUnit = Module(new ALUSubtractor(config))
  adderUnit.io.A := Isolate(io.A, AdderEnable)
  adderUnit.io.B := Isolate(io.B, AdderEnable)
  adderUnit.io.Cin := false.B // 普通加法没有进位输入
  subtractorUnit.io.A := Isolate(io.A, SubtractorEnable)
  subtractorUnit.io.B := Isolate(io.B, SubtractorEnable)
  ConnectShiftAndLogic()
  ConnectResultSelect(
    adderSum = adderUnit.io.sum,
    subResult = subtractorUnit.io.sub,
    slt = subtractorUnit.io.slt,
    sltu = subtractorUnit.io.sltu,
    addw = adderUnit.io.sumWord,
    subw = subtractorUnit.io.subWord
  )
}
