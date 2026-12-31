#pragma once
// Aurelis Lyra 1.9.9 Beta7 "Incursion": Special Environment core.
//
// 31 fixed songs each own a dedicated environment (Beta1-6: 30 songs;
// Beta7 appends song 31, "The End Of The World" -> Incursion, at the
// stable index 30; see kIncursionIndex / isIncursion). When a catalog song is
// recognised the special environment activates and every other environment
// is force-suppressed (Controller::forceOffOthers) WITHOUT touching the
// user's stored settings; when the song ends / master is toggled off /
// preview ends, suppression lifts and the previous environment resumes
// exactly as configured (restore semantics). Rendering lives in
// SpecialScenes.hpp; this header has no render or settings-store dependency.
//
// Recognition policy (Ana: covers trigger):
//  - Title must match a catalog title EXACTLY after normalisation
//    (case/punctuation/apostrophes folded, "(Official Audio/Video/Lyrics/
//    Remastered/feat.../Cover/...)" decorations stripped, "Artist - Title"
//    YouTube-style prefixes split). Similar/partial titles never trigger:
//    "Perfect Day", "Moonlight", "Golden Hour" do not match.
//  - Artist is OPTIONAL for distinctive titles, so any cover/remix-artist
//    upload of e.g. "Bohemian Rhapsody" triggers.
//  - GENERIC titles (Perfect, Flowers, Golden, Demons, Happier, Faded,
//    Experience, Remember Me, The End Of The World) additionally
//    REQUIRE an artist match
//    (artist field or the "Artist - Title" prefix), because exact-title
//    songs by other artists are common and would false-positive. A cover
//    of a generic title therefore only triggers when the original artist
//    is credited somewhere in title/artist metadata. This is the one
//    deliberate exception to "covers always trigger".
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace lyra_special {

inline constexpr int kCount = 31;
// Beta7 Incursion is always appended last so indices 0..29 (settings
// array + serialize format) never move.
inline constexpr int kIncursionIndex = 30;
inline constexpr bool isIncursion(int index) {
  return index == kIncursionIndex;
}

struct CatalogEntry {
  std::string_view title;
  std::string_view artist;       // display artist
  std::string_view environment;  // environment display name
  bool generic = false;          // generic title: artist match required
  std::string_view artistAliases{};  // '|'-separated extra credited names
  std::string_view titleAliases{};   // '|'-separated exact alternate titles
};

// Fixed catalog, order is stable (settings array + serialize format key on
// it). Do not reorder in later betas; append only with a format bump.
inline constexpr std::array<CatalogEntry, kCount> kCatalog{{
    {"Moonlight Sonata", "Beethoven", "Moonlight Piano", false,
     "ludwig van beethoven", "moonlight sonata 1st movement"},
    {"River Flows in You", "Yiruma", "Sakura Piano"},
    {"Canon in D", "Pachelbel", "Wedding Aisle", false,
     "johann pachelbel", "canon in d major"},
    {"Interstellar Main Theme", "Hans Zimmer", "Event Horizon"},
    {"He's a Pirate", "Klaus Badelt", "Storm Deck", false,
     "hans zimmer", ""},
    {"Experience", "Ludovico Einaudi", "Rising Tide", true},
    {"Fly Me to the Moon", "Frank Sinatra", "Lunar Orbit"},
    {"Space Oddity", "David Bowie", "Planet Drift"},
    {"Bohemian Rhapsody", "Queen", "Opera Stage"},
    {"Take On Me", "a-ha", "Sketch World"},
    {"Blinding Lights", "The Weeknd", "Neon Highway"},
    {"Levitating", "Dua Lipa", "Disco Orbit"},
    {"As It Was", "Harry Styles", "Golden Carousel"},
    {"Anti-Hero", "Taylor Swift", "Midnight Mirror"},
    {"Flowers", "Miley Cyrus", "Bloom Field", true},
    {"Perfect", "Ed Sheeran", "Starlight Dance", true},
    {"Someone Like You", "Adele", "Rainy Piano"},
    {"Viva la Vida", "Coldplay", "Fallen Kingdom"},
    {"Counting Stars", "OneRepublic", "Star Vault"},
    {"Demons", "Imagine Dragons", "Ember Heart", true},
    {"Believer", "Imagine Dragons", "Pain Forge"},
    {"Happier", "Marshmello & Bastille", "Paper Sky", true,
     "marshmello|bastille", ""},
    {"Faded", "Alan Walker", "Lost City", true},
    {"On My Way", "Alan Walker", "Desert Road"},
    {"Let It Go", "Idina Menzel", "Ice Palace"},
    {"Under the Sea", "Samuel E. Wright", "Coral Stage", false,
     "samuel e wright|the little mermaid", ""},
    {"A Whole New World", "Peabo Bryson & Regina Belle", "Magic Carpet",
     false, "peabo bryson|regina belle|aladdin", ""},
    {"Remember Me", "Miguel & Benjamin Bratt", "Marigold Bridge", true,
     "miguel|benjamin bratt|coco", ""},
    {"We Don't Talk About Bruno", "Encanto Cast", "Casita Rooms", false,
     "encanto|carolina gaitan|mauro castillo", ""},
    {"Golden", "HUNTR/X", "Golden Stage", true,
     "huntrix|kpop demon hunters", ""},
    // Beta7 song 31. Generic title (many same-title songs), so the
    // artist is required; the "(From Avengers: ...)" soundtrack
    // decoration is stripped by isDecoration and an Avengers credit
    // is accepted as the credited variant.
    {"The End Of The World", "Sienna Spiro", "Incursion", true,
     "avengers", ""},
}};

// ---------------------------------------------------------------------------
// Normalisation
// ---------------------------------------------------------------------------
namespace detail {

// Fold one UTF-8 sequence starting at s[i] to ASCII where a common Latin
// diacritic/curly-punctuation equivalent exists. Returns bytes consumed and
// appends 0+ chars to out. Unknown sequences become a space (separator),
// except apostrophe-like marks which join ("he's" -> "hes").
inline size_t foldUtf8(std::string_view s, size_t i, std::string& out) {
  const auto c = static_cast<unsigned char>(s[i]);
  if (c < 0x80) {
    if (c == '\'' || c == '`') return 1;  // join, don't separate
    if (std::isalnum(c)) out += char(std::tolower(c));
    else out += ' ';
    return 1;
  }
  auto byte = [&](size_t k) -> unsigned char {
    return i + k < s.size() ? static_cast<unsigned char>(s[i + k]) : 0;
  };
  if (c == 0xE2 && byte(1) == 0x80 && (byte(2) == 0x99 || byte(2) == 0x98))
    return 3;  // curly apostrophe: join
  if (c == 0xC3 && byte(1)) {  // Latin-1 supplement letters
    const unsigned char b = byte(1);
    char base = ' ';
    if ((b >= 0x80 && b <= 0x85) || (b >= 0xA0 && b <= 0xA5)) base = 'a';
    else if (b == 0x87 || b == 0xA7) base = 'c';
    else if ((b >= 0x88 && b <= 0x8B) || (b >= 0xA8 && b <= 0xAB)) base = 'e';
    else if ((b >= 0x8C && b <= 0x8F) || (b >= 0xAC && b <= 0xAF)) base = 'i';
    else if (b == 0x91 || b == 0xB1) base = 'n';
    else if ((b >= 0x92 && b <= 0x96) || (b >= 0xB2 && b <= 0xB6)) base = 'o';
    else if ((b >= 0x99 && b <= 0x9C) || (b >= 0xB9 && b <= 0xBC)) base = 'u';
    else if (b == 0x9D || b == 0xBD || b == 0xBF) base = 'y';
    out += base;
    return 2;
  }
  // Any other multibyte sequence: skip it as a separator.
  size_t n = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
  out += ' ';
  return std::min(n, s.size() - i);
}

inline std::string collapseSpaces(std::string s) {
  std::string out;
  bool pendingSpace = false;
  for (char ch : s) {
    if (ch == ' ') { pendingSpace = !out.empty(); continue; }
    if (pendingSpace) out += ' ';
    pendingSpace = false;
    out += ch;
  }
  return out;
}

// Lowercase, fold diacritics/apostrophes, punctuation -> single spaces.
inline std::string normalize(std::string_view s) {
  std::string raw;
  raw.reserve(s.size());
  for (size_t i = 0; i < s.size();) i += foldUtf8(s, i, raw);
  return collapseSpaces(raw);
}

inline bool containsWord(std::string_view haystack, std::string_view word) {
  // Word-boundary search on an already-normalised string.
  size_t pos = 0;
  while ((pos = haystack.find(word, pos)) != std::string_view::npos) {
    const bool leftOk = pos == 0 || haystack[pos - 1] == ' ';
    const size_t end = pos + word.size();
    const bool rightOk = end == haystack.size() || haystack[end] == ' ';
    if (leftOk && rightOk) return true;
    pos = end;
  }
  return false;
}

// Decoration keywords: a bracketed group or trailing dash segment naming
// one of these is metadata, not part of the song title.
inline bool isDecoration(std::string_view normalizedSegment) {
  static constexpr std::array<std::string_view, 30> kWords{
      "official", "audio", "video", "lyrics", "lyric", "remastered",
      "remaster", "feat", "ft", "featuring", "cover", "version", "remix",
      "live", "acoustic", "piano", "instrumental", "karaoke", "sped",
      "slowed", "reverb", "extended", "radio", "edit", "soundtrack", "ost",
      "visualizer", "mv", "theme", "avengers"};
  for (std::string_view w : kWords)
    if (containsWord(normalizedSegment, w)) return true;
  // "(From Encanto)", "(From \"Coco\")" style soundtrack credits.
  if (normalizedSegment.rfind("from ", 0) == 0) return true;
  return false;
}

// Remove decoration bracket groups and feat/ft tails from a raw title,
// before normalisation. Non-decoration brackets keep their text so e.g.
// "(1st Movement)" can still match a title alias.
inline std::string stripDecorations(std::string_view title) {
  std::string out;
  for (size_t i = 0; i < title.size();) {
    const char ch = title[i];
    if (ch == '(' || ch == '[' || ch == '{') {
      const char close = ch == '(' ? ')' : ch == '[' ? ']' : '}';
      const size_t end = title.find(close, i + 1);
      if (end != std::string_view::npos) {
        const std::string_view inner = title.substr(i + 1, end - i - 1);
        if (!isDecoration(normalize(inner))) {
          out += ' ';
          out += inner;
          out += ' ';
        }
        i = end + 1;
        continue;
      }
    }
    out += ch;
    ++i;
  }
  // Unbracketed "feat. X" / "ft X" / "featuring X" tail.
  const std::string norm = normalize(out);
  for (std::string_view marker : {" feat ", " ft ", " featuring "}) {
    const size_t pos = norm.find(marker);
    if (pos != std::string::npos) return norm.substr(0, pos);
  }
  return norm;
}

// Candidate normalised titles from a raw title field: the whole cleaned
// title plus, for "Artist - Title" / "Title - Artist" shapes, each dash
// segment that is not pure decoration. The other segment is returned via
// `prefixArtist` so generic titles can credit the embedded artist.
inline std::vector<std::string> titleCandidates(std::string_view rawTitle,
                                                std::string& prefixArtist) {
  std::vector<std::string> out;
  auto add = [&](std::string s) {
    if (!s.empty() &&
        std::find(out.begin(), out.end(), s) == out.end())
      out.push_back(std::move(s));
  };
  add(stripDecorations(rawTitle));
  // Split the raw title on " - " (also en/em dash variants normalised to
  // spaces would lose the boundary, so split pre-normalisation).
  std::vector<std::string_view> parts;
  size_t start = 0;
  for (size_t i = 0; i + 2 < rawTitle.size(); ++i) {
    if (rawTitle[i] == ' ' && rawTitle[i + 1] == '-' && rawTitle[i + 2] == ' ') {
      parts.push_back(rawTitle.substr(start, i - start));
      start = i + 3;
      i += 2;
    }
  }
  if (!parts.empty()) {
    parts.push_back(rawTitle.substr(start));
    for (size_t i = 0; i < parts.size(); ++i) {
      const std::string seg = stripDecorations(parts[i]);
      if (seg.empty()) continue;
      // A segment that exactly names a catalog title/alias is the song,
      // never decoration ("Hans Zimmer - Interstellar Main Theme":
      // "theme" is a decoration word but the segment is the title).
      bool catalog = false;
      for (const auto& e : kCatalog) {
        if (seg == normalize(e.title)) { catalog = true; break; }
        std::string_view al = e.titleAliases;
        while (!al.empty() && !catalog) {
          const size_t bar = al.find('|');
          if (seg == normalize(al.substr(0, bar))) catalog = true;
          if (bar == std::string_view::npos) break;
          al.remove_prefix(bar + 1);
        }
        if (catalog) break;
      }
      if (!catalog && isDecoration(seg)) continue;
      add(seg);
      // Every other segment may be the credited artist.
      for (size_t j = 0; j < parts.size(); ++j)
        if (j != i) {
          if (!prefixArtist.empty()) prefixArtist += ' ';
          prefixArtist += normalize(parts[j]);
        }
    }
  }
  return out;
}

// Artist credit check: every token of the credited name appears as a word
// in the normalised artist string (handles "Ed Sheeran - Topic", VEVO,
// "feat." guests, "Marshmello & Bastille" order swaps via aliases).
inline bool artistMatches(const CatalogEntry& e,
                          const std::string& normalizedArtist) {
  if (normalizedArtist.empty()) return false;
  auto nameMatches = [&](std::string_view name) {
    const std::string n = normalize(name);
    if (n.empty()) return false;
    size_t pos = 0;
    while (pos < n.size()) {
      const size_t sp = n.find(' ', pos);
      const std::string_view token =
          std::string_view(n).substr(pos, sp == std::string::npos
                                              ? std::string::npos
                                              : sp - pos);
      if (token != "and" && !containsWord(normalizedArtist, token))
        return false;
      if (sp == std::string::npos) break;
      pos = sp + 1;
    }
    return true;
  };
  if (nameMatches(e.artist)) return true;
  std::string_view aliases = e.artistAliases;
  while (!aliases.empty()) {
    const size_t bar = aliases.find('|');
    if (nameMatches(aliases.substr(0, bar))) return true;
    if (bar == std::string_view::npos) break;
    aliases.remove_prefix(bar + 1);
  }
  return false;
}

inline bool titleMatches(const CatalogEntry& e,
                         const std::vector<std::string>& candidates) {
  auto exact = [&](std::string_view name) {
    const std::string n = normalize(name);
    return std::find(candidates.begin(), candidates.end(), n) !=
           candidates.end();
  };
  if (exact(e.title)) return true;
  std::string_view aliases = e.titleAliases;
  while (!aliases.empty()) {
    const size_t bar = aliases.find('|');
    if (exact(aliases.substr(0, bar))) return true;
    if (bar == std::string_view::npos) break;
    aliases.remove_prefix(bar + 1);
  }
  return false;
}

}  // namespace detail

// Returns catalog index 0..30 or -1. See header comment for the policy.
inline int matchSpecial(std::string_view title, std::string_view artist) {
  if (title.empty()) return -1;
  std::string prefixArtist;
  const auto candidates = detail::titleCandidates(title, prefixArtist);
  std::string artistNorm = detail::normalize(artist);
  if (!prefixArtist.empty()) {
    if (!artistNorm.empty()) artistNorm += ' ';
    artistNorm += prefixArtist;
  }
  int titleOnly = -1;
  for (int i = 0; i < kCount; ++i) {
    const CatalogEntry& e = kCatalog[size_t(i)];
    if (!detail::titleMatches(e, candidates)) continue;
    if (detail::artistMatches(e, artistNorm)) return i;  // strongest
    if (!e.generic && titleOnly < 0) titleOnly = i;       // cover trigger
  }
  return titleOnly;
}

// ---------------------------------------------------------------------------
// Per-environment settings (>=7 fields), array[31] with defaults, backup
// serialize/parse. Values are percents / indices like NewEnvironments.hpp.
// ---------------------------------------------------------------------------
struct EnvSettings {
  int intensity = 100;       // 0..200 overall alpha/presence
  int color = 0;             // 0..5 palette variant (0 = signature)
  int speed = 100;           // 0..200 animation speed
  int beat = 100;            // 0..200 beat-reaction strength
  int size = 100;            // 50..200 scene scale
  int distance = 100;        // 50..200 anchor distance from player
  int particleDensity = 100; // 0..200 particle count
  bool operator==(const EnvSettings&) const = default;
};
inline constexpr int kSettingFields = 7;
inline constexpr std::array<std::string_view, kSettingFields> kSettingNames{
    "Intensity", "Color", "Speed", "Beat", "Size", "Distance",
    "ParticleDensity"};
// Size range matches the WebUI contract sp{i}Size [25,250] (integration
// bugfix: was 50..200, which silently clamped studio slider values).
inline constexpr std::array<int, kSettingFields> kSettingLows{
    0, 0, 0, 0, 25, 50, 0};
inline constexpr std::array<int, kSettingFields> kSettingHighs{
    200, 5, 200, 200, 250, 200, 200};

inline int getField(const EnvSettings& s, int field) {
  switch (field) {
    case 0: return s.intensity; case 1: return s.color;
    case 2: return s.speed;     case 3: return s.beat;
    case 4: return s.size;      case 5: return s.distance;
    default: return s.particleDensity;
  }
}
inline void setField(EnvSettings& s, int field, int value) {
  if (field < 0 || field >= kSettingFields) return;
  value = std::clamp(value, kSettingLows[size_t(field)],
                     kSettingHighs[size_t(field)]);
  switch (field) {
    case 0: s.intensity = value; break; case 1: s.color = value; break;
    case 2: s.speed = value; break;     case 3: s.beat = value; break;
    case 4: s.size = value; break;      case 5: s.distance = value; break;
    default: s.particleDensity = value; break;
  }
}
inline EnvSettings clampSettings(EnvSettings s) {
  for (int f = 0; f < kSettingFields; ++f) setField(s, f, getField(s, f));
  return s;
}

// Signature defaults per environment: calm classical scenes run slower and
// sparser, dance scenes faster with stronger beat response. Index order =
// kCatalog order.
inline EnvSettings defaultSettings(int index) {
  //            inten col speed beat size dist part
  static constexpr std::array<EnvSettings, kCount> kDefaults{{
      {100,0,55,45,110,100,70},    // Moonlight Piano
      {100,0,60,50,105,100,110},   // Sakura Piano
      {100,0,65,55,110,110,80},    // Wedding Aisle
      {110,0,50,70,120,120,90},    // Event Horizon
      {110,0,110,110,110,110,100}, // Storm Deck
      {100,0,60,65,115,110,90},    // Rising Tide
      {100,0,75,70,105,110,90},    // Lunar Orbit
      {100,0,55,60,115,120,100},   // Planet Drift
      {110,0,85,100,110,105,80},   // Opera Stage
      {100,0,105,105,100,95,60},   // Sketch World
      {115,0,125,130,105,100,110}, // Neon Highway
      {115,0,120,140,100,100,130}, // Disco Orbit
      {105,0,100,110,105,100,100}, // Golden Carousel
      {100,0,80,95,100,95,80},     // Midnight Mirror
      {105,0,90,105,105,100,130},  // Bloom Field
      {100,0,65,60,100,95,110},    // Starlight Dance
      {95,0,70,55,105,100,120},    // Rainy Piano
      {110,0,85,100,115,115,90},   // Fallen Kingdom
      {105,0,95,110,110,115,140},  // Star Vault
      {110,0,90,120,105,100,110},  // Ember Heart
      {115,0,105,140,105,100,120}, // Pain Forge
      {105,0,95,110,105,105,110},  // Paper Sky
      {105,0,85,115,110,110,100},  // Lost City
      {105,0,100,110,110,115,80},  // Desert Road
      {110,0,70,75,115,110,120},   // Ice Palace
      {105,0,80,90,105,100,130},   // Coral Stage
      {105,0,75,80,110,110,100},   // Magic Carpet
      {110,0,85,100,105,100,130},  // Marigold Bridge
      {110,0,95,115,105,100,100},  // Casita Rooms
      {115,0,110,130,110,105,130}, // Golden Stage
      {115,0,70,90,100,100,140},   // Incursion (size/distance locked
                                   // in renderScene; see SpecialScenes)
  }};
  if (index < 0 || index >= kCount) return {};
  return kDefaults[size_t(index)];
}

struct Settings {
  std::array<EnvSettings, kCount> env{};
  Settings() {
    for (int i = 0; i < kCount; ++i) env[size_t(i)] = defaultSettings(i);
  }
  EnvSettings& operator[](int i) { return env[size_t(std::clamp(i, 0, kCount - 1))]; }
  const EnvSettings& operator[](int i) const {
    return env[size_t(std::clamp(i, 0, kCount - 1))];
  }
  bool operator==(const Settings&) const = default;
};

// Backup format: "SPENV1;<i>:<7 csv ints>;..." Only non-default entries are
// written, so a fresh install serialises to just the header. Parse is
// tolerant: unknown/garbled entries are skipped, values clamped, missing
// environments keep defaults (forward/backward compatible within v1).
inline std::string serializeSettings(const Settings& s) {
  std::string out = "SPENV1";
  for (int i = 0; i < kCount; ++i) {
    if (s.env[size_t(i)] == defaultSettings(i)) continue;
    out += ';';
    out += std::to_string(i);
    out += ':';
    for (int f = 0; f < kSettingFields; ++f) {
      if (f) out += ',';
      out += std::to_string(getField(s.env[size_t(i)], f));
    }
  }
  return out;
}
inline Settings parseSettings(std::string_view text) {
  Settings s;
  if (text != "SPENV1" && text.rfind("SPENV1;", 0) != 0) return s;
  text.remove_prefix(6);
  while (!text.empty()) {
    if (text.front() == ';') text.remove_prefix(1);
    const size_t semi = text.find(';');
    const std::string_view entry =
        text.substr(0, semi == std::string_view::npos ? text.size() : semi);
    text.remove_prefix(semi == std::string_view::npos ? text.size() : semi);
    const size_t colon = entry.find(':');
    if (colon == std::string_view::npos) continue;
    auto parseInt = [](std::string_view v, int& out) {
      if (v.empty()) return false;
      int sign = 1, value = 0;
      size_t i = 0;
      if (v[0] == '-') { sign = -1; i = 1; }
      if (i >= v.size()) return false;
      for (; i < v.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(v[i]))) return false;
        value = value * 10 + (v[i] - '0');
        if (value > 100000) return false;
      }
      out = sign * value;
      return true;
    };
    int index = -1;
    if (!parseInt(entry.substr(0, colon), index) || index < 0 ||
        index >= kCount)
      continue;
    std::string_view fields = entry.substr(colon + 1);
    EnvSettings parsed = defaultSettings(index);
    bool ok = true;
    for (int f = 0; f < kSettingFields && ok; ++f) {
      const size_t comma = fields.find(',');
      const std::string_view v =
          fields.substr(0, comma == std::string_view::npos ? fields.size()
                                                           : comma);
      int value = 0;
      ok = parseInt(v, value);
      if (ok) setField(parsed, f, value);
      if (comma == std::string_view::npos) {
        ok = ok && f == kSettingFields - 1;
        break;
      }
      fields.remove_prefix(comma + 1);
    }
    if (ok) s.env[size_t(index)] = parsed;
  }
  return s;
}

// ---------------------------------------------------------------------------
// Song phase from progress + energy
// ---------------------------------------------------------------------------
enum class Phase { Intro, Verse, Chorus, Outro };
inline Phase phaseFor(float progress01, float energy01, bool playing) {
  if (!playing) return Phase::Intro;
  const float p = std::clamp(progress01, 0.f, 1.f);
  const float e = std::clamp(energy01, 0.f, 1.f);
  if (p >= 0.88f) return Phase::Outro;
  if (p < 0.10f && e < 0.75f) return Phase::Intro;
  if (e >= 0.62f) return Phase::Chorus;
  if (p >= 0.32f && p <= 0.78f && e >= 0.45f) return Phase::Chorus;
  return p < 0.16f ? Phase::Intro : Phase::Verse;
}
inline float phaseScale(Phase p) {
  switch (p) {
    case Phase::Intro: return 0.65f;
    case Phase::Verse: return 0.88f;
    case Phase::Chorus: return 1.16f;
    case Phase::Outro: return 0.72f;
  }
  return 1.f;
}

// ---------------------------------------------------------------------------
// Activation state machine (pure logic; settings are never read or written)
// ---------------------------------------------------------------------------
struct ToastEvent {
  enum class Type { Activated, Restored } type;
  int index;        // environment concerned (-1 for a plain restore)
  bool preview;     // activation came from studio preview, not the song
};

struct Controller {
  bool masterEnabled = true;   // master toggle, default ON
  int active = -1;             // song-matched environment (target)
  int preview = -1;            // studio preview override, -1 = none
  bool previewVerse = false;   // Beta10 verse-representative preview
  // Beta11 preview scrub: representative song progress 0..1 for the
  // previewed scene (ordinary scenes only; Incursion preview stays
  // the .5 impact moment). Verse/Chorus toggle and the WebUI scrub
  // slider share this one path (25% / 75%). Backward compatible:
  // starting a preview without scrubbing lands on the Beta10
  // representative for the current verse flag (verse .25, chorus
  // .5, matching the WebUI slider's initial 50%).
  float previewProgress = 0.5f;
  void setPreviewVerse(bool v) {
    previewVerse = v;
    previewProgress = v ? 0.25f : 0.75f;
  }
  // Scrubbing starts the preview itself (the WebUI also sends the
  // specialEnvPreview setting on release; same index is a no-op
  // there, so the scrubbed progress survives).
  void setPreviewProgress(int index, float progress01) {
    if (index < 0 || index >= kCount) return;
    previewProgress = std::clamp(progress01, 0.f, 1.f);
    previewVerse = previewProgress < 0.5f;
    if (preview != index) {
      preview = index;
      retarget();
    }
  }
  bool forceOffOthers = false; // parent suppresses all other environments
  Phase phase = Phase::Intro;
  float phaseScaleSmooth = phaseScale(Phase::Intro);

  // Crossfade state: `shown` fades in, `leaving` fades out. Render both
  // while leaving >= 0 (parent halves each scene budget during overlap).
  int shown = -1;
  float shownFade = 0.f;
  int leaving = -1;
  float leavingFade = 0.f;

  // Beta10 transition freeze: the leaving scene keeps the render
  // inputs it was last shown with, captured in retarget() at the
  // moment it starts leaving. Without this the 0.6s fade-out was
  // rendered with the NEXT song's progress/duration/phase, so
  // skipping near the end of Incursion snapped the ending planets
  // back to the tiny intro planets over the new song. The caller
  // must render `leaving` with these leaving* values, never with
  // the current song/preview inputs.
  float leavingProgress = 0.f;
  float leavingDurationSec = 0.f;
  float leavingEnergy = 0.f;
  float leavingPhaseScale = phaseScale(Phase::Intro);
  Phase leavingPhase = Phase::Intro;
  bool leavingPlaying = false;
  bool leavingPreview = false;
  bool leavingPreviewVerse = false;  // Beta11 freeze, as above
  // Last shown-scene inputs, captured by update() while that scene
  // is `shown` (preview inputs included: progress .5, duration 0).
  // retarget() copies them into the leaving* snapshot above.
  int lastShownIndex = -1;
  float lastProgress = 0.f;
  float lastDurationSec = 0.f;
  float lastEnergy = 0.f;
  bool lastPlaying = false;
  bool lastPreview = false;

  std::vector<ToastEvent> toasts;  // drain with takeToasts()

  int target() const {
    // Beta10: an explicit studio preview may run before the master
    // toggle is on (default off must not hide the feature); song
    // scenes still require master. setMaster(false) clears preview.
    if (preview >= 0) return preview;
    return masterEnabled ? active : -1;
  }
  bool anyShown() const { return shown >= 0 || leaving >= 0; }

  void setMaster(bool on) {
    if (!on) {
      // Turning master off ends any preview for good (it does not
      // resume when master returns; the recognised song does), and
      // retarget() emits one sane Restored toast naming the scene
      // that was showing (preview or song) if suppression was on.
      const bool hadPreview = preview >= 0;
      preview = -1;
      if (!masterEnabled && !hadPreview) return;
      masterEnabled = false;
      retarget();
      return;
    }
    if (masterEnabled) return;
    masterEnabled = true;
    retarget();
  }
  void setPreview(int index) {
    index = (index >= 0 && index < kCount) ? index : -1;
    if (preview == index) return;  // keep any scrubbed progress
    preview = index;
    if (index >= 0) previewProgress = previewVerse ? 0.25f : 0.5f;
    retarget();
  }
  // Feed the recognised song each track change (or every frame; cheap).
  // matched = matchSpecial(title, artist), playing = playback running.
  // A paused catalog song keeps its environment (it is still "the song");
  // only a non-catalog track or playback stop with no match restores.
  void onSong(int matched, bool playing) {
    const int next = (playing || matched >= 0) ? matched : -1;
    if (active == next) return;
    active = (next >= 0 && next < kCount) ? next : -1;
    retarget();
  }
  void onPlaybackStopped() { onSong(-1, false); }

  // Advance fades + phase. progress01/energy01/durationSec describe
  // the SHOWN scene's song (or the preview stand-ins .5/0); they are
  // captured as the last shown inputs for the Beta10 leaving freeze.
  // A leaving-only update (shown < 0) captures nothing, so the next
  // song can never overwrite the frozen leaving snapshot.
  void update(float dt, float progress01, float energy01, bool playing,
              float durationSec = 0.f) {
    dt = std::clamp(dt, 0.f, 0.25f);
    phase = phaseFor(progress01, energy01, playing);
    const float want = phaseScale(phase);
    const float k = 1.f - std::exp(-dt / 0.9f);
    phaseScaleSmooth += (want - phaseScaleSmooth) * k;
    if (shown >= 0) {
      shownFade = std::min(1.f, shownFade + dt / 0.75f);   // Beta10 single restore curve
      lastShownIndex = shown;
      lastProgress = std::clamp(progress01, 0.f, 1.f);
      lastDurationSec = std::max(0.f, durationSec);
      lastEnergy = std::clamp(energy01, 0.f, 1.f);
      lastPlaying = playing;
      lastPreview = preview >= 0 && shown == preview;
    }
    if (leaving >= 0) {
      leavingFade -= dt / 0.75f;                            // Beta10 single restore curve
      if (leavingFade <= 0.f) {
        leaving = -1; leavingFade = 0.f;
        leavingPlaying = leavingPreview = false;
      }
    }
  }

  std::vector<ToastEvent> takeToasts() {
    std::vector<ToastEvent> out;
    out.swap(toasts);
    return out;
  }

 private:
  void retarget() {
    const int want = target();
    if (want == shown) {
      // Re-activating the scene that was leaving: cancel the fade-out.
      if (leaving == want) {
        leaving = -1; leavingFade = 0.f;
        leavingPlaying = leavingPreview = false;
      }
      forceOffOthers = want >= 0;
      return;
    }
    const bool wasForcing = forceOffOthers;
    if (want >= 0 && want == leaving && shown >= 0) {
      // Crossfade reversal (A -> B -> A before the fade ends): swap
      // shown/leaving and keep both fades, instead of overwriting the
      // leaving scene and restarting A from invisible.
      const int oldShown = shown;
      const float oldFade = shownFade;
      shown = want;
      shownFade = leavingFade;
      leaving = oldShown;
      leavingFade = oldFade;
      leavingProgress = lastProgress;
      leavingDurationSec = lastDurationSec;
      leavingEnergy = lastEnergy;
      leavingPhase = phase;
      leavingPhaseScale = phaseScaleSmooth;
      leavingPlaying = lastPlaying;
      leavingPreview = lastPreview;
      leavingPreviewVerse = previewVerse;
      forceOffOthers = true;
      toasts.push_back({ToastEvent::Type::Activated, want, preview >= 0});
      return;
    }
    if (shown >= 0 && shown != want) {
      leaving = shown;
      leavingFade = shownFade;
      // Beta10: freeze the leaving scene at its last shown inputs
      // (phase/phaseScaleSmooth still describe the old song here;
      // update() for the new target has not run yet). A scene that
      // never rendered a frame has shownFade 0 and stays invisible,
      // so the last* fallback values are never seen.
      leavingProgress = lastProgress;
      leavingDurationSec = lastDurationSec;
      leavingEnergy = lastEnergy;
      leavingPhase = phase;
      leavingPhaseScale = phaseScaleSmooth;
      leavingPlaying = lastPlaying;
      leavingPreview = lastPreview;
      leavingPreviewVerse = previewVerse;
    }
    shown = want;
    shownFade = want >= 0 ? 0.f : 0.f;
    forceOffOthers = want >= 0;
    if (want >= 0) {
      toasts.push_back({ToastEvent::Type::Activated, want, preview >= 0});
    } else if (wasForcing) {
      // Restore: suppression lifts, previous environment resumes from its
      // untouched stored settings. Toast names the scene that ended.
      toasts.push_back({ToastEvent::Type::Restored, leaving, false});
    }
  }
};

}  // namespace lyra_special
