package RISCV
import chisel3._
class GPR(val EnableDebug: Boolean = true) extends Module {
  val io = IO(new Bundle {
    val WriteData = Input(UInt(32.W))
    val WriteAddress = Input(UInt(5.W))
    val WriteEnable = Input(Bool())
    val ReadAddress1 = Input(UInt(5.W))
    val ReadData1 = Output(UInt(32.W))
    val ReadAddress2 = Input(UInt(5.W))
    val ReadData2 = Output(UInt(32.W))
    val DebugReadAddress = if (EnableDebug) Some(Input(UInt(5.W))) else None
    val DebugReadData = if (EnableDebug) Some(Output(UInt(32.W))) else None
  })
  val RegisterFile = Module(
    new RegisterFile(
      AddressWidth = 4,
      DataWidth = 32,
      InitializeZero = true,
      EnableDebug = EnableDebug
    )
  )
  RegisterFile.io.WriteData := io.WriteData
  // 只拿4bit，接口还是继续5bit，等后面RV32I再说
  RegisterFile.io.WriteAddress := io.WriteAddress(3, 0)
  // 理论上来说不忽略也可以吧，反正是自己用RV32E编译的程序
  RegisterFile.io.WriteEnable := io.WriteEnable && !io.WriteAddress(4)
  RegisterFile.io.ReadAddress1 := io.ReadAddress1(3, 0)
  RegisterFile.io.ReadAddress2 := io.ReadAddress2(3, 0)
  //后面如果支持I了，就删掉，先做暂时的16到31号寄存器都回0吧
  io.ReadData1 := Mux(io.ReadAddress1(4), 0.U(32.W), RegisterFile.io.ReadData1)
  io.ReadData2 := Mux(io.ReadAddress2(4), 0.U(32.W), RegisterFile.io.ReadData2)
  if (EnableDebug) {
    RegisterFile.io.DebugReadAddress.get := io.DebugReadAddress.get(3, 0)
    io.DebugReadData.get := Mux(
      io.DebugReadAddress.get(4),
      0.U(32.W),
      RegisterFile.io.DebugReadData.get
    )
  }
}
