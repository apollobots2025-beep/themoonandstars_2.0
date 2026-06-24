# MoonAndStars 2.0 Architecture

MoonAndStars 2.0 keeps the original Qt/QML application shape and adds a scalable astronomy platform foundation.

## Catalog pipeline

`CatalogLoader` coordinates provider objects (`CatalogProvider`, `AbstractCatalogProvider`, `GaiaProvider`, `SimbadProvider`, `NedProvider`, `ExoplanetProvider`, `MessierProvider`, and `NgcProvider`). Providers own source-specific request generation and parsing. The loader supplies robust networking behavior: TLS peer verification, transfer timeouts, retries with exponential backoff, cancellation, progress signals, local seeds, and final deduplication.

## Storage and scaling

`CatalogStore` persists normalized object rows in SQLite using WAL journaling and indexes for category and sky-coordinate access. The schema is intentionally page-oriented (`loadPage(offset, limit, category)`) so future binary-cache and multi-terabyte chunk stores can be added without redesigning UI consumers.

## Scene graph and hierarchy

`UniverseNode`/`SceneNode` and derived object nodes model the traversable hierarchy: Universe → Observable Universe → Laniakea → Virgo → Local Group → Milky Way → Solar System → Sun → Earth. Render nodes can be attached to these logical nodes as datasets scale.

## Flight

`TravelController` is now inertia based. Thrust changes velocity, velocity persists as drift, and normal/boost/hyperboost modes alter acceleration without imposing an artificial speed cap.

## Rendering/UI

QML remains Qt Quick 3D based. The upgraded CMake build packages all QML files through `qt_add_qml_module`. Current rendering uses emissive PBR spheres as the fallback representation; the data model exposes category, source, distance, size, and coordinates needed by later billboard/instancing renderers.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Qt 6 development packages with Core, Gui, Quick, QuickControls2, Quick3D, Network, Sql, and Test modules are required. Runtime validation also needs the Qt Quick, Qt Quick Controls, Qt Quick Templates, Qt Quick Window, and QtQml WorkerScript QML modules installed.
