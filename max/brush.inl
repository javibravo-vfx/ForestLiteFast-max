LR"FLF(
(
 global FLFBrushNode, FLFBrushCenter, FLFBrushLast, FLFBrushColor, FLFBrushUnit, FLFBrushDraw, FLFBrushTrack
 if selection.count == 1 and classof selection[1].baseObject == ForestLiteFast and isValidNode selection[1].terrain do
 (
  FLFBrushNode = selection[1]
  FLFBrushCenter = undefined
  FLFBrushLast = undefined
  FLFBrushUnit = units.decodeValue "1m"
  FLFBrushColor = color 78 201 201
  fn FLFBrushDraw =
  (
   if FLFBrushCenter != undefined and isValidNode FLFBrushNode do
   (
    local radius = FLFBrushNode.brushRadius * FLFBrushUnit
    local pts = for a = 0 to 350 by 10 collect (FLFBrushCenter + [cos a, sin a, 0] * radius)
    gw.setTransform (matrix3 1)
    gw.setColor #line FLFBrushColor
    gw.polyline pts true
    gw.enlargeUpdateRect #whole
   )
  )
  fn FLFBrushTrack msg ir obj faceNum shift ctrl alt =
  (
   if msg == #mouseAbort or not isValidNode FLFBrushNode then return #stop
   if ir == undefined or obj == undefined then return #continue
   FLFBrushCenter = ir.pos
   FLFBrushColor = if ctrl then (color 224 96 96) else (color 78 201 201)
   local rad = FLFBrushNode.brushRadius
   if msg == #mousePoint do FLFBrushLast = undefined
   if (msg == #mousePoint or msg == #mouseMove) and (FLFBrushLast == undefined or (distance FLFBrushLast ir.pos) > (rad * FLFBrushUnit * 0.3)) do
   (
    local xy = ir.pos * (1000.0 / FLFBrushUnit)
    local size = (rad * 1000.0) as integer
    if ctrl do size = -size
    local prev = FLFBrushNode.strokes
    if prev == undefined do prev = ""
    if (filterString prev " ").count >= 30000 then
    (
     messageBox "This Forest has 10,000 brush strokes, the maximum. Use a second Forest."
     return #stop
    )
    FLFBrushNode.strokes = prev + ((xy.x as integer) as string) + " " + ((xy.y as integer) as string) + " " + (size as string) + " "
    FLFBrushLast = ir.pos
   )
   redrawViews()
   #continue
  )
  registerRedrawViewsCallback FLFBrushDraw
  try (undo "Forest brush" on (mouseTrack on:FLFBrushNode.terrain prompt:"Drag to grow, Ctrl to erase, right-click to finish" trackCallback:FLFBrushTrack)) catch ()
  unregisterRedrawViewsCallback FLFBrushDraw
  FLFBrushNode = undefined
  FLFBrushCenter = undefined
  redrawViews()
 )
)
)FLF"
