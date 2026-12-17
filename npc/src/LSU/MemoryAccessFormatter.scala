package RISCV
import chisel3._
import chisel3.util._
class MemoryAccessFormatterIO extends Bundle {
  val Address = Input(UInt(32.W))
  val MemoryWidth = Input(UInt(2.W))
  val StoreData = Input(UInt(32.W))
  val ReadData = Input(UInt(32.W))
  val LoadSigned = Input(Bool())
  val WriteData = Output(UInt(32.W))
  val WriteStrobe = Output(UInt(4.W))
  val LoadData = Output(UInt(32.W))
}
class MemoryAccessFormatter extends Module {
  val io = IO(new MemoryAccessFormatterIO)
  val AddressOffset = io.Address(1, 0)
  val WriteData = WireDefault(0.U(32.W))
  val WriteStrobe = WireDefault(0.U(4.W))
  switch(io.MemoryWidth) {
    is(MemoryWidth.byte) {
      switch(AddressOffset) {
        is("b00".U) {
          WriteData := Cat(0.U(24.W), io.StoreData(7, 0))
          WriteStrobe := "b0001".U
        }
        is("b01".U) {
          WriteData := Cat(0.U(16.W), io.StoreData(7, 0), 0.U(8.W))
          WriteStrobe := "b0010".U
        }
        is("b10".U) {
          WriteData := Cat(0.U(8.W), io.StoreData(7, 0), 0.U(16.W))
          WriteStrobe := "b0100".U
        }
        is("b11".U) {
          WriteData := Cat(io.StoreData(7, 0), 0.U(24.W))
          WriteStrobe := "b1000".U
        }
      }
    }
    is(MemoryWidth.halfword) {
      WriteData := Mux(
        io.Address(1),
        Cat(io.StoreData(15, 0), 0.U(16.W)),
        Cat(0.U(16.W), io.StoreData(15, 0))
      )
      WriteStrobe := Mux(io.Address(1), "b1100".U, "b0011".U)
    }
    is(MemoryWidth.word) {
      WriteData := io.StoreData(31, 0)
      WriteStrobe := "b1111".U
    }
  }
  io.WriteData := WriteData
  io.WriteStrobe := WriteStrobe
  val ByteData = MuxLookup(AddressOffset, io.ReadData(7, 0))(
    Seq(
      "b00".U -> io.ReadData(7, 0),
      "b01".U -> io.ReadData(15, 8),
      "b10".U -> io.ReadData(23, 16),
      "b11".U -> io.ReadData(31, 24)
    )
  )
  val HalfwordData =
    Mux(io.Address(1), io.ReadData(31, 16), io.ReadData(15, 0))
  val ByteDataExtended = Mux(
    io.LoadSigned,
    Cat(Fill(24, ByteData(7)), ByteData),
    Cat(0.U(24.W), ByteData)
  )
  val HalfwordDataExtended = Mux(
    io.LoadSigned,
    Cat(Fill(16, HalfwordData(15)), HalfwordData),
    Cat(0.U(16.W), HalfwordData)
  )
  io.LoadData := MuxLookup(io.MemoryWidth, io.ReadData(31, 0))(
    Seq(
      MemoryWidth.byte -> ByteDataExtended,
      MemoryWidth.halfword -> HalfwordDataExtended,
      MemoryWidth.word -> io.ReadData(31, 0)
    )
  )
}
