ThisBuild / scalaVersion := "2.13.18"
ThisBuild / organization := "vedit.examples"

lazy val root = (project in file(".")).settings(
  name := "chisel-counter",
  libraryDependencies += "org.chipsalliance" %% "chisel" % "7.16.0",
  scalacOptions ++= Seq("-language:reflectiveCalls", "-deprecation", "-feature"),
  addCompilerPlugin("org.chipsalliance" % "chisel-plugin" % "7.16.0" cross CrossVersion.full)
)
