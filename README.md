# Forest Lite Fast

Simple scatter for 3ds Max 2027. Work in progress: version 0.2.0 has not been used in production.

## Install

1. Close 3ds Max.
2. Copy the `ForestLiteFast` folder to `C:\ProgramData\Autodesk\ApplicationPlugins`.
3. Open 3ds Max and assign **Create Forest** (Customize User Interface, category *Lite Fast*) to a button or a key.

## Use

Select the ground and the plants, then run **Create Forest**. The widest object becomes the surface.
You can also create one by hand in Create > Geometry > Lite Fast.

- **Models**: as many as you want. The slider sets how often each one appears.
- **Surface**: plants follow it when it moves. Areas steeper than *Slope* stay empty.
- **Look**: start from Forest, Grass or Rocks. *Spacing* keeps plants from overlapping.
- **Display**: viewport only. The render is always complete.
- **Update materials**: rebuilds the Forest material after you give a model a different material.

## Known limits

- V-Ray instancing has not been measured yet. Try memory with few plants first.
- V-Ray proxies render as their preview mesh.
- Up to 1,000,000 plants per Forest.
- Forests saved with 0.1.0 open without their models.

Building and tests: [docs/development.md](docs/development.md)
