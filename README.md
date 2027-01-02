<p align="center"><img src="assets/ForestLiteFast.png" width="104" alt="Forest Lite Fast"></p>
<h1 align="center">Forest Lite Fast</h1>
<p align="center">Simple scatter for 3ds Max 2027</p>
<p align="center"><img src="docs/panel.png" width="720" alt="The Forest Lite Fast panel"></p>

Select the ground and the plants, run **Create Forest**, done.

## Install

Use Studio Installer with 3ds Max closed. Or copy the `ForestLiteFast` folder of the [latest release](https://github.com/javibravo-vfx/ForestLiteFast-max/releases/latest) to `C:\ProgramData\Autodesk\ApplicationPlugins`.

**Create Forest** is in Customize User Interface, category *Lite Fast*. You can also create a Forest by hand in Create > Geometry > Lite Fast.

## Use

- **Models**: your own objects, with their materials, scale and pivot. *Amount* sets how often each one appears. Click a name for its height in metres and its own scale.
- **Ready plants**: eleven grasses and trees, and mixes of two with a density that suits them.
- **Surface**: plants stay attached to it. Make it bigger and new ones appear at the border, the rest do not move.
- **Look**: start from Trees, Grass or Rocks. *Spacing* keeps plants from overlapping.
- **Pattern**: grids, rows and natural patches, with a live top view.
- **Areas**: grow inside or outside closed splines, from an image, by slope or by height.
- **Paint**: add plants of the model you choose, erase paths and clearings, or bring back what you erased.
- **Display**: viewport only. The render is always complete.
- **Animation**: on a moving surface plants stay the same on every frame, upright or leaning with it.
- **Advanced**: plant along a spline, on helpers or on Particle Flow, and simplify ready plants far from a camera.

## Known limits

- Experimental: not used in production yet.
- V-Ray instancing has not been measured. Check memory with few plants first.
- V-Ray proxies render as their preview mesh.
- Up to 1,000,000 plants per Forest.
- Animated surfaces keep their plants while they keep the same triangles.
- Scenes saved with versions before 0.9 lose their paint; before 0.8 they are not compatible.

Building and tests: [docs/development.md](docs/development.md)

<p align="center"><a href="https://ko-fi.com/R6R51FQ52H"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support me on Ko-fi"></a></p>
