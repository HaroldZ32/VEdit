ThisBuild / scalaVersion := "2.13.12"
ThisBuild / organization := "vedit.examples"

lazy val root = (project in file(".")).settings(
  name := "spinalhdl-counter",
  libraryDependencies ++= Seq(
    "com.github.spinalhdl" %% "spinalhdl-core" % "1.15.1",
    "com.github.spinalhdl" %% "spinalhdl-lib" % "1.15.1"
  )
)
