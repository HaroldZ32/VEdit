import chisel3._
import circt.stage.ChiselStage

class Counter(width: Int) extends Module {
  val io = IO(new Bundle {
    val en  = Input(Bool())
    val out = Output(UInt(width.W))
  })
  val cnt = RegInit(0.U(width.W))
  when(io.en) { cnt := cnt + 1.U }
  io.out := cnt
}

object CounterMain extends App {
  val sv = ChiselStage.emitSystemVerilog(new Counter(8))
  val out = new java.io.File("rtl/Counter.sv")
  out.getParentFile.mkdirs()
  java.nio.file.Files.write(out.toPath, sv.getBytes("UTF-8"))
  require(sv.contains("module Counter"),
    "generated SystemVerilog does not declare module Counter")
  println("CHISEL-OK width=8 rtl=rtl/Counter.sv")
}
