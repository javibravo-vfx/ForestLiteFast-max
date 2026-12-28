-- Run with a ForestLiteFast selected to assign the palette, or in an empty scene.
(
 fn plantMaterial label tint rough =
 (
  local m = PhysicalMaterial name:label
  m.base_color = tint
  m.roughness = rough
  m
 )
 fn palette =
 (
  local mat = multimaterial numsubs:6 name:"FLF Botanical"
  local colors = #(color 57 96 25, color 120 145 46, color 188 151 78, color 86 58 36, color 42 81 29, color 193 183 160)
  local labels = #("Grass","Fresh growth","Straw","Bark","Leaves","Birch bark")
  for i=1 to 6 do mat.materialList[i] = plantMaterial labels[i] colors[i] (if i==4 or i==6 then 0.8 else 0.55)
  mat
 )
 if objects.count == 0 then
 (
  undo "Forest Lite Fast lawn demo" on
  (
   local u = units.decodeValue "1m"
   local patch = plane name:"FLF_Soil" width:(3*u) length:(3*u) widthsegs:3 lengthsegs:3
   patch.material = plantMaterial "Earth" (color 62 45 28) 0.85
   local lawn = ForestLiteFast name:"FLF_Lawn" pos:[0,0,0]
   lawn.plantPreset = 2
   lawn.previewPercent = 100
   lawn.material = palette()
   lawn.terrain = patch
   select lawn
   max zoomext sel all
  )
 )
 else if selection.count == 1 and (classof $ == ForestLiteFast) then
 (
  if $.material == undefined or (queryBox "Replace the selected Forest material?") do
  (
   undo "Assign Forest palette" on ($.material = palette())
  )
 )
 else messageBox "Select one Forest Lite Fast object or start in an empty scene."
)
