# Spotify public URL conversion and Orpheon sources

No Spotify sign-in or Web Player runtime. Public track and playlist links are read from the metadata in Spotify's public embed pages; no token, cookie, account or audio extraction. Convert to YouTube IDs using title, artist, duration, and recording-version matching. Keep original Spotify ID where available for compatible Orpheon extensions, which are tried before the ordinary YouTube engine. Existing saved Spotify IDs can still be resolved. Unmatched songs are skipped; the playlist summary reports skipped and potentially truncated items. Public embed pages may only expose the first 100 tracks and may change without notice. Private playlists are not supported. Conversion is local to the Bridge; no YouTube playlist is created on a user's account.

Settings → Extensions & audio sources: install community packages or trusted ZIP/index URLs, review permissions, enable/disable, configure and reorder. The pinned upstream Orpheon runtime is unchanged. Optional extension auth and attestation are not supported; providers must be authorized for the content. Native Media3 handles extension audio; real-device compatibility and public catalog responses must be tested. 

The GitHub workflow replaces the same prerelease assets only after successful tests, package and signing checks. Release body intentionally empty.
