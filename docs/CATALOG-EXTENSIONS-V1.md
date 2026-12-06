# Aurelis Lyra catalog extensions v1

Beta3 supports opt-in catalog discovery on both Classic and Modern UI. Install a provider's HTTPS base URL or an explicit HTTPS manifest URL ending in `.json`, then enable it. The built-in sources remain the default. A provider receives a search query only when the built-in text search returns no tracks and that provider is selected.

## Manifest

A manifest is a JSON object (32 KiB maximum), served at a user-supplied HTTPS URL. Example (illustrative only, not a live provider):

```json
{"schema":"aurelis.catalog.v1","searchPath":"/catalog/find","queryParameter":"keyword"}
```

Lyra makes a GET request on the same HTTPS origin to the specified path with the query parameter and `limit=24`. Only ASCII path segments containing letters, digits, underscores and hyphens are accepted. The query parameter defaults to `q`. Unknown schema versions are rejected.

The search response must be a JSON object with a `tracks` array. Each row must provide a valid 11-character YouTube video ID (or supported YouTube HTTPS URL) and title, optionally artist. Up to 24 results are accepted; duplicate IDs and invalid rows are dropped. Artwork for external providers is derived from the verified-format video ID rather than provider-supplied URLs. Playback remains with the built-in resolver.

Legacy base URLs still use `/api/v1/search?provider=youtube&q=...&limit=24`. An extension is never required for embedded playback. Manifest requests are bounded and cancellable, with no redirects or proxies and public-address DNS enforcement. A manifest cannot change the request origin, execute script, request local files, supply credentials or headers, or specify audio URLs.

## Scope and testing

This is a deliberately restricted declarative adapter runtime, not a general JavaScript plug-in engine or third-party marketplace. No live provider is bundled. Third-party formats and repository interoperability require their actual protocol specifications and security review. Current UI provides install/edit, enable/disable and removal through the existing two source slots. A manifest is fetched on use; there is no background update or separate marketplace browser.

Automated fixtures verify same-origin path validation, query encoding, schema rejection, private and reserved address rejection, and artwork isolation. Device and live provider tests are still required.

### Response mapping and refresh

For providers with different JSON field names, optional declarative keys `resultsPath`, `idField`, `titleField`, `artistField` and `urlField` select a nested result array (up to three object keys) and simple row fields. For example `"resultsPath":"data.items","idField":"videoId","titleField":"name","artistField":"creator"`. Defaults remain compatible with the original tracks array. No dynamic expressions, code, header injection or URL templates are allowed. Mapping processes at most 24 rows. Valid manifests are cached for five minutes, up to four manifests; failed search invalidates the relevant cache. Changes to a provider manifest are picked up after expiry or failure. This is not a third-party script runtime.

## Repository v1

Both interfaces support user-configured HTTPS repository URLs. Index requests are explicit, isolated, and limited to 64 KiB. Example schema: `{"schema":"aurelis.repository.v1","extensions":[{"name":"Example provider","description":"Catalog metadata","manifest":"https://catalog.example/source.json"}]}`. Up to eight validated unique manifest links are displayed. Modern: Settings > Catalog extensions > Browse extension repository. Classic: Engine settings > Extension repository, select target slot and tap Install. Installation replaces the selected slot and leaves it disabled. No auto-enabling, script execution or arbitrary playback. No live index is bundled; example URLs are illustrative. Device and live index tests remain required.

## Metadata script runtime

Optional `script` is an array of up to 12 loop-free instructions. Fields are limited to title and artist. Operations: trim, replace (literal from/to), prefix, suffix, lowercase, dropIfEmpty, dropIfContains. Strings and results are bounded. Example: `{"op":"replace","field":"title","from":"[Official]","to":""}`. No arbitrary JavaScript, Java reflection, storage or network access is provided.

## Authorized progressive audio fallback

A manifest may declare `streamPath` (same-origin route) and optional `streamIdParameter` (default id). The provider returns `{"authorized":true,"url":"https://catalog.example/audio.mp3","mime":"audio/mpeg"}` for media it has permission to distribute. The assertion is not independent proof of rights. Only a track returned by that still-enabled source in the current process is eligible, and only if built-in audio resolution yields no URL. Media3 and asynchronous preparation must be enabled. The fallback uses a restricted OkHttp data source, same HTTPS origin, public DNS, no redirect, and progressive audio only. No DRM, account credentials, external download integration, arbitrary URLs, or Platform MediaPlayer fallback for extension audio. A real authorized provider is required for runtime testing.

Audio fallback requires a separate per-source opt-in (off by default). It is reset on source replacement, disable, or removal. Existing enabled catalog-only extensions do not automatically gain audio permission. Modern UI shows a confirmation before allowing audio fallback; Classic uses the explicit audio setting. The provider receives the selected video ID, not game state or credentials.
