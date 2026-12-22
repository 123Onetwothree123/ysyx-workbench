package RISCV
import chisel3._
class GPR(val EnableDebug: Boolean = true) extends Module {
  val io = IO(new Bundle {
    val WriteData = Input(UInt(32.W))
    val WriteAddress = Input(UInt(4.W))
    val WriteEnable = Input(Bool())
    val ReadAddress1 = Input(UInt(4.W))
    val ReadData1 = Output(UInt(32.W))
    val ReadAddress2 = Input(UInt(4.W))
    val ReadData2 = Output(UInt(32.W))
    val DebugReadAddress = if (EnableDebug) Some(Input(UInt(4.W))) else None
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
  RegisterFile.io.WriteAddress := io.WriteAddress
  RegisterFile.io.WriteEnable := io.WriteEnable
  RegisterFile.io.ReadAddress1 := io.ReadAddress1
  RegisterFile.io.ReadAddress2 := io.ReadAddress2
  io.ReadData1 := RegisterFile.io.ReadData1
  io.ReadData2 := RegisterFile.io.ReadData2
  if (EnableDebug) {
    RegisterFile.io.DebugReadAddress.get := io.DebugReadAddress.get
    io.DebugReadData.get := RegisterFile.io.DebugReadData.get
  }
}
