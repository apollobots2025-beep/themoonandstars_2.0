# Catalog System

## Providers

A provider implements:

- `id()` stable source key
- `displayName()` user-facing source name
- `requests()` network jobs to stream
- `parse()` conversion to `UniverseRecord`

Implemented providers include Gaia, SIMBAD, NED, NASA Exoplanet Archive, Messier seeds, and NGC seeds.

## Loader behavior

1. Load SQLite/legacy JSON cache immediately for fast startup.
2. Seed local built-in catalogs.
3. Queue provider network requests.
4. Apply 15-second transfer timeouts and TLS peer verification.
5. Retry failed jobs up to two times with exponential backoff.
6. Emit `progress(completed,total)` for UI reporting.
7. Deduplicate by rounded coordinates and name/source id.
8. Store final records in SQLite and legacy JSON cache.

## SQLite schema

The `objects` table stores stars, galaxies, nebulae, exoplanets, clusters, and metadata-compatible fields: source, source id, display name, category, RA, Dec, distance, radius, magnitude, and measurement flags.

## Scaling path

The current interface is deliberately chunk/page based. Future work can add octree chunk ids, binary packed columns, and object-class-specific side tables while preserving the same provider and UI contracts.
