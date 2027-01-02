-- Create Forest: select the surface and the plants, run it, done.
-- The widest object of the selection becomes the surface.
macroScript CreateForest category:"Lite Fast" buttonText:"Create Forest" tooltip:"Create Forest from selection"
(
	fn footprint n = ((n.max.x - n.min.x) * (n.max.y - n.min.y))
	fn usable n = (superClassOf n == GeometryClass and classOf n != ForestLiteFast and classOf n != TargetObject)
	on execute do
	(
		local picked = for n in selection where usable n collect n
		local surface = undefined
		for n in picked where surface == undefined or footprint n > footprint surface do surface = n
		local plants = for n in picked where n != surface collect n

		undo "Create Forest" on
		(
			local f = ForestLiteFast name:(uniqueName "Forest") pos:[0,0,0]
			if surface != undefined do f.terrain = surface
			local subs = #()
			for n in plants do
			(
				append f.models n
				append f.weights 50.0
				-- Same order the plugin uses for material ids.
				local m = n.material
				if classOf m == Multimaterial and m.numsubs > 0
					then for i = 1 to m.numsubs do append subs m.materialList[i]
					else append subs m
			)
			if subs.count > 0 do
			(
				for i = 1 to subs.count where subs[i] == undefined do subs[i] = StandardMaterial name:"No material"
				local mm = Multimaterial name:"Forest materials" numsubs:subs.count
				for i = 1 to subs.count do mm.materialList[i] = subs[i]
				f.material = mm
			)
			-- Plants follow the surface, so the Forest itself never moves.
			setTransformLockFlags f #all
			select f
		)
		max modify mode
	)
)
