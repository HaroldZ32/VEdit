import spinal.core._

class Counter(width: Int) extends Component {
  val io = new Bundle {
    val en = in Bool ()
    val q  = out UInt (width bits)
  }
  val cnt = RegInit(U(0, width bits))
  when(io.en) { cnt := cnt + 1 }
  io.q := cnt
}

object CounterMain extends App {
  val report = SpinalConfig(targetDirectory = "rtl").generateVerilog(new Counter(8))
  val paths = report.rtlSourcesPaths.toSeq
  require(paths.nonEmpty, "SpinalHDL generated no RTL file")
  require(report.getRtlString.contains("module Counter"),
    "generated Verilog does not declare module Counter")
  println(s"SPINALHDL-OK width=8 rtl=${paths.mkString(",")}")
}
