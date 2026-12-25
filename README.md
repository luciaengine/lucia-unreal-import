# Asset Importer for Unreal (.uasset/.umap) — Lucia Engine Package

Independent external package for importing `.uasset`/`.umap` projects and supported archive formats into native Lucia Engine scenes, models, materials, shader graphs, splines, terrains, and procedural geometry graphs.

## Install in Lucia Editor

Open **Package Manager** in Lucia Editor and add this Git URL:

```text
git+https://github.com/luciaengine/lucia-unreal-import.git#v1.0.0
```

Or pin `main`:

```text
git+https://github.com/luciaengine/lucia-unreal-import.git#main
```

## Building the managed converter

The companion `.NET 10` converter source lives under `Tools/UnrealConverter/`:

```bash
dotnet publish Tools/UnrealConverter/UnrealConverter.csproj -c Release -o Tools
```

## Notice

Unreal® and Unreal Engine® are trademarks or registered trademarks of Epic Games, Inc. in the United States and elsewhere. MetaHuman is a trademark of Epic Games, Inc. Lucia Engine and this package are not affiliated with, endorsed by, or sponsored by Epic Games, Inc.

No Epic Games software, proprietary Oodle binaries, or copyrighted assets are bundled. Users are responsible for complying with the license terms of any `.uasset`, `.umap`, `.pak`, `.utoc`, or `.dna` files they import. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).
