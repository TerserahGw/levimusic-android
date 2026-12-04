# 1.8.3 Beta1 development

Capsule styles share a fixed viewport; default length is 50% of the previous 58%-of-screen width. Font scale also scales the capsule dimensions. Length, height, overflow and intensity controls are in HUD Lyrics. A short capsule suppresses time/equalizer accessories so that text has room. Both Aurora Karaoke and Capsule Highlight use timestamp-aware splitting or scrolling.

NetEase now tries matched AMLL TTML and native YRC, then line LRC. Bridge and Embedded share the resolver via sync_shared.py. AMLL database: https://github.com/amll-dev/amll-ttml-db (individual lyrics retain applicable rights). No synthesized word timestamps are added. Line-only cache expires more quickly than native word-timed cache.

Development branch only. Smoke checks do not certify an Android build, device rendering, or live provider availability. Additional providers, translation, and playback prefetch changes require further integration and validation.
