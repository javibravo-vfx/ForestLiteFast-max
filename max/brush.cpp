#include <max.h>
#include <maxscript/maxscript.h>

// Only the fixed script compiled into the plugin is executed. Scene data is
// numeric.
bool startForestBrush() {
  return ExecuteMAXScriptScript(LR"FLF(
(
 global FLFBrushNode, FLFBrushCenter, FLFBrushLast, FLFBrushColor, FLFBrushUnit, FLFBrushDraw, FLFBrushTrack
 if selection.count != 1 or (classof $ != ForestLiteFast) then
  messageBox "Select one Forest Lite Fast object first."
 else if not isValidNode $.terrain or $.distributionMode > 1 then
  messageBox "Choose Terrain and Surface or Image first."
 else (
  FLFBrushNode = $
  FLFBrushCenter = undefined
  FLFBrushLast = undefined
  FLFBrushUnit = units.decodeValue "1m"
  FLFBrushColor = color 18 232 239
  fn FLFBrushDraw = (
   if FLFBrushCenter != undefined and isValidNode FLFBrushNode do (
    local radius = FLFBrushNode.brushM * FLFBrushUnit
    local pts = for a=0 to 350 by 10 collect (FLFBrushCenter + [cos a,sin a,0]*radius)
    gw.setTransform (matrix3 1)
    gw.setColor #line FLFBrushColor
    gw.polyline pts true
    gw.enlargeUpdateRect #whole
   )
  )
  fn FLFBrushTrack msg ir obj faceNum shift ctrl alt = (
   if msg == #mouseAbort or not isValidNode FLFBrushNode then return #stop
   if ir == undefined or obj == undefined then return #continue
   FLFBrushCenter = ir.pos
   FLFBrushColor = if ctrl then (color 255 78 49) else (color 18 232 239)
   local rad = FLFBrushNode.brushM
   if msg == #mousePoint do FLFBrushLast = undefined
   if (msg == #mousePoint or msg == #mouseMove) and (FLFBrushLast == undefined or (distance FLFBrushLast ir.pos) > (rad * FLFBrushUnit * 0.3)) do (
    local xy = ir.pos * (1000.0 / FLFBrushUnit)
    local sizeMM = (rad * 1000.0) as integer
    if ctrl do sizeMM = -sizeMM
    local prev = FLFBrushNode.flfStrokes
    if prev == undefined do prev = ""
    if prev.count - (substituteString prev " " "").count >= 30000 then (
      messageBox "Brush capacity reached. Clear strokes or start a second Forest."
      return #stop
    )
    FLFBrushNode.flfStrokes = prev + ((xy.x as integer) as string) + " " + ((xy.y as integer) as string) + " " + (sizeMM as string) + " "
    FLFBrushLast = ir.pos
   )
   redrawViews()
   #continue
  )
  registerRedrawViewsCallback FLFBrushDraw
  local problem = undefined
  try (
   undo "Forest brush" on (
    mouseTrack on:FLFBrushNode.terrain prompt:"Paint / Ctrl erase / Right-click finish" trackCallback:FLFBrushTrack
   )
  ) catch (problem = getCurrentException())
  unregisterRedrawViewsCallback FLFBrushDraw
  FLFBrushNode = undefined
  FLFBrushCenter = undefined
  redrawViews()
  if problem != undefined do messageBox problem
 )
)
)FLF",
                                MAXScript::ScriptSource::NonEmbedded,
                                FALSE) != FALSE;
}
