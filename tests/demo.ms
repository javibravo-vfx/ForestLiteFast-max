-- Run once in an empty scene. Does not reset the scene or change the renderer.
(
 if objects.count != 0 then messageBox "Open an empty scene first."
 else undo "Forest Lite Fast demo" on
 (
  local unitM = units.decodeValue "1m"
  local forest = ForestLiteFast name:"FLF_Test" pos:[0,0,0]
  local ground = plane name:"FLF_Ground" width:(10*unitM) length:(10*unitM) widthsegs:10 lengthsegs:10
  local treeA = cone name:"FLF_A" radius1:(unitM*0.23) radius2:0 height:(unitM*1.1) sides:8 pos:[-7*unitM,0,0]
  local treeB = box name:"FLF_B" width:(unitM*0.35) length:(unitM*0.35) height:(unitM*0.55) pos:[-7*unitM,unitM,0]
  forest.terrain = ground
  forest.modelA = treeA
  forest.modelB = treeB
  forest.weightA = 3.0
  forest.weightB = 1.0
  forest.density = 1.0
  forest.previewPercent = 100
  forest.seed = 42
  forest.wirecolor = color 70 208 140
  select forest
  max zoomext sel all
  format "Forest Lite Fast: preview triangles for 100 objects, got %\n" ((snapshotAsMesh forest).numfaces)
 )
)
