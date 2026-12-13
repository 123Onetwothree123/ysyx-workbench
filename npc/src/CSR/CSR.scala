package RISCV
import chisel3._
import chisel3.util._
class CSRIO extends Bundle {
  val Address = Input(UInt(12.W))
  val WriteEnable = Input(Bool())
  val WriteData = Input(UInt(32.W))
  val ReadData = Output(UInt(32.W))
  val Illegal = Output(Bool())
  val TrapRequest = Input(Bool())
  val TrapPC = Input(UInt(32.W))
  val TrapCause = Input(UInt(32.W))
  val TrapTval = Input(UInt(32.W))
  val TrapTarget = Output(UInt(32.W))
  val MretRequest = Input(Bool())
  val MretTarget = Output(UInt(32.W))
  val mstatus = Output(UInt(32.W))
  val mtvec = Output(UInt(32.W))
  val mepc = Output(UInt(32.W))
  val mcause = Output(UInt(32.W))
  val mtval = Output(UInt(32.W))
  val mcycle = Output(UInt(64.W))
}
class CSR extends Module {
  val io = IO(new CSRIO)
  val mstatus = Module(new mstatus)
  val mtvec = Module(new mtvec)
  val mepc = Module(new mepc)
  val mcause = Module(new mcause)
  val mtval = Module(new mtval)
  val mcycle = Module(new mcycle)
  val mvendorid = Module(new mvendorid)
  val marchid = Module(new marchid)
  mstatus.io.WriteEnable := io.WriteEnable && io.Address === CSRAddressMap.mstatus
  mtvec.io.WriteEnable := io.WriteEnable && io.Address === CSRAddressMap.mtvec
  mepc.io.WriteEnable := io.WriteEnable && io.Address === CSRAddressMap.mepc
  mcause.io.WriteEnable := io.WriteEnable && io.Address === CSRAddressMap.mcause
  mtval.io.WriteEnable := io.WriteEnable && io.Address === CSRAddressMap.mtval
  mcycle.io.WriteEnable := io.WriteEnable &&
    (io.Address === CSRAddressMap.mcycle || io.Address === CSRAddressMap.mcycleh)
  mstatus.io.WriteData := io.WriteData
  mtvec.io.WriteData := io.WriteData
  mepc.io.WriteData := io.WriteData
  mcause.io.WriteData := io.WriteData
  mtval.io.WriteData := io.WriteData
  mcycle.io.WriteData := io.WriteData
  mcycle.io.WriteHigh := io.Address === CSRAddressMap.mcycleh
  mstatus.io.TrapRequest := io.TrapRequest
  mstatus.io.MretRequest := io.MretRequest
  mepc.io.TrapRequest := io.TrapRequest
  mepc.io.TrapPC := io.TrapPC
  mcause.io.TrapRequest := io.TrapRequest
  mcause.io.TrapCause := io.TrapCause
  mtval.io.TrapRequest := io.TrapRequest
  mtval.io.TrapTval := io.TrapTval
  io.ReadData := MuxCase(
    0.U(32.W),
    Seq(
      (io.Address === CSRAddressMap.mstatus) -> mstatus.io.ReadData,
      (io.Address === CSRAddressMap.mtvec) -> mtvec.io.ReadData,
      (io.Address === CSRAddressMap.mepc) -> mepc.io.ReadData,
      (io.Address === CSRAddressMap.mcause) -> mcause.io.ReadData,
      (io.Address === CSRAddressMap.mtval) -> mtval.io.ReadData,
      (io.Address === CSRAddressMap.mcycle) -> mcycle.io.ReadDataLow,
      (io.Address === CSRAddressMap.mcycleh) -> mcycle.io.ReadDataHigh,
      (io.Address === CSRAddressMap.mvendorid) -> mvendorid.io.ReadData,
      (io.Address === CSRAddressMap.marchid) -> marchid.io.ReadData
    )
  )
  val Implemented =
    io.Address === CSRAddressMap.mstatus ||
      io.Address === CSRAddressMap.mtvec ||
      io.Address === CSRAddressMap.mepc ||
      io.Address === CSRAddressMap.mcause ||
      io.Address === CSRAddressMap.mtval ||
      io.Address === CSRAddressMap.mcycle ||
      io.Address === CSRAddressMap.mcycleh ||
      io.Address === CSRAddressMap.mvendorid ||
      io.Address === CSRAddressMap.marchid
  val ReadOnly =
    io.Address === CSRAddressMap.mvendorid ||
      io.Address === CSRAddressMap.marchid
  io.Illegal := !Implemented || (io.WriteEnable && ReadOnly)
  io.TrapTarget := Cat(mtvec.io.ReadData(31, 2), 0.U(2.W))
  io.MretTarget := mepc.io.ReadData
  io.mstatus := mstatus.io.ReadData
  io.mtvec := mtvec.io.ReadData
  io.mepc := mepc.io.ReadData
  io.mcause := mcause.io.ReadData
  io.mtval := mtval.io.ReadData
  io.mcycle := Cat(mcycle.io.ReadDataHigh, mcycle.io.ReadDataLow)
}
