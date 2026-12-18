package RISCV
import chisel3._
class RegisterFile(
    val AddressWidth: Int = 4, // 先做RV32E吧，真的很犹豫到底要不要做RV32I
    val DataWidth: Int = 32,
    val EnableDebug: Boolean = true,
    val InitializeZero: Boolean = true // 复位清零吧，我不知道该不该这么设计
) extends Module {
  val io = IO(new Bundle {
    val WriteData = Input(UInt(DataWidth.W))
    val WriteAddress = Input(UInt(AddressWidth.W))
    val WriteEnable = Input(Bool())
    val ReadAddress1 = Input(UInt(AddressWidth.W))
    val ReadData1 = Output(UInt(DataWidth.W))
    val ReadAddress2 = Input(UInt(AddressWidth.W))
    val ReadData2 = Output(UInt(DataWidth.W))
    // 给调试的，也许我应该后面再加一个类似于C++宏条件编译的东西，毕竟流片是需要面积的
    val DebugReadAddress = if (EnableDebug) Some(Input(UInt(AddressWidth.W))) else None
    val DebugReadData = if (EnableDebug) Some(Output(UInt(DataWidth.W))) else None
  })
  val registers =
    if (InitializeZero) {
      RegInit(VecInit(Seq.fill(1 << AddressWidth)(0.U(DataWidth.W))))
    } else {
      Reg(Vec(1 << AddressWidth, UInt(DataWidth.W)))
    }
  // 把0号寄存器封死
  val WriteEnableInternal = io.WriteEnable && io.WriteAddress =/= 0.U
  when(WriteEnableInternal) { // 同步写
    registers(io.WriteAddress) := io.WriteData // 时序逻辑电路写入
  }
  // 这个写穿透的设计思路是AI提供的，主要目的是解决WB和ID同一拍读写同一寄存器的RAW冒险
  private def ReadRegister(address: UInt): UInt =
    Mux(
      WriteEnableInternal && address === io.WriteAddress, // 这一拍在写，并且写地址和读地址相同
      io.WriteData, // 如果条件成立，直接返回写数据
      Mux(address === 0.U, 0.U(DataWidth.W), registers(address))
    )
  io.ReadData1 := ReadRegister(io.ReadAddress1)
  io.ReadData2 := ReadRegister(io.ReadAddress2)
  if (EnableDebug) {
    io.DebugReadData.get := ReadRegister(io.DebugReadAddress.get)
  }
}
