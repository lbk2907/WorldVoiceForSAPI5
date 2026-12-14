// WorldVoice.h - what the voice and the configuration program share: the settings, the installed SAPI 5 voices,
// and WorldVoice's language detection (the NVDA add-on's languageDetection, rule for rule).
//
// Settings, HKCU\SOFTWARE\WorldVoice:
//   MainLanguage       the main language, e.g. "en" (its voice reads anything with no script). Missing, or no installed
//                      voice speaks it: the language Windows is displayed in (StartingLanguage). With no voice chosen
//                      for it, Windows' default voice takes its place (see VoiceMap)
//   LatinLanguage      the language assumed for Latin characters when the text around them is not a Latin language
//   HanLanguage        the same for CJK characters (Han): "zh", "ja" or "ko"
//   ArabicLanguage, CyrillicLanguage, DevanagariLanguage   the same for those scripts
//   BengaliLanguage, EthiopicLanguage, HebrewLanguage, TibetanLanguage, TifinaghLanguage   the same, for scripts the
//                      add-on has no setting for
//   NumberLanguage     "main" (the default: the main language), "default" (numbers follow the text around them, the
//                      add-on's name for its own default), or a language: WorldVoice's number language
//   Voices\<language>  the voice for that language (a SAPI 5 voice token id); missing = none: WorldVoice does
//                      not switch to that language. With no voice chosen at all, Windows' default voice reads
//                      everything (see VoiceMap).
//   Adjustments\<language>  DWORDs RatePercent, PitchPercent, VolumePercent, each 0..100, 50 = as the speaking
//                      program asks: rate and pitch added to the program's, rate as percent / 5 - 10 (SAPI's steps,
//                      -10..10), pitch as NVDA's percent / 2 - 25, over which a voice spans its whole range; the volume
//                      multiplied by percent / 50 (0 silent, 100 twice the program's). A Rate, Pitch or Volume found
//                      instead is an older save, in whole steps: Rate and Volume -10..10, Pitch -25..25
//   NumberMode         "none", "value" (the default) or "number" (digit by digit): WorldVoice's number mode
//   NumberGroupSize    DWORD 0..2147483647 (default 0, no groups): cuts numbers into pieces of that many digits, in
//                      every number mode. Not the old GroupSize, which the settings program saved as 3 for everyone
//                      and which only counted in the old Group mode
//   NumberWaitFactor   DWORD 0..1000 (default 0): the pause in ms between numbers, and with a group size between a
//                      number's pieces and around a number
//   PunctuationPause   DWORD 1 (the default): pauses at punctuation, PunctuationWaitFactor long; 0: none
//   PunctuationWaitFactor  DWORD 0..1000 (default 0): the pause in ms at punctuation
//   RemovePunctuation  DWORD 1: the punctuation marks where a pause can go are left out of the text; 0 (the default)
//   PunctuationCharacters  the marks those are, as typed (missing: none)
//   Log                DWORD 1: the voice writes %TEMP%\WorldVoice.log
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <cwctype>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "ScriptData.h"

namespace wv {

static const wchar_t* const kSettingsKey = L"SOFTWARE\\WorldVoice";
static const wchar_t* const kVoicesKey = L"SOFTWARE\\WorldVoice\\Voices";
static const wchar_t* const kAdjustmentsKey = L"SOFTWARE\\WorldVoice\\Adjustments";
static const wchar_t* const kNoVoice = L"-";
// SAPI XML <context id="WorldVoiceTest:<language>">: the configuration program's test of one language's voice.
static const wchar_t* const kTestContext = L"WorldVoiceTest:";

// {47BE0B8C-0DF1-4FB0-BBE9-5EA76A365C4C}
static const CLSID CLSID_WorldVoice = { 0x47be0b8c, 0x0df1, 0x4fb0, { 0xbb, 0xe9, 0x5e, 0xa7, 0x6a, 0x36, 0x5c, 0x4c } };
static const wchar_t* const kClsidText = L"{47BE0B8C-0DF1-4FB0-BBE9-5EA76A365C4C}";

// ---------------------------------------------------------------------------
// Characters
// ---------------------------------------------------------------------------

static const CodeRange* FindRange(const CodeRange* table, size_t n, uint32_t cp) {
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (table[mid].last < cp) lo = mid + 1; else hi = mid;
    }
    return (lo < n && table[lo].first <= cp && cp <= table[lo].last) ? &table[lo] : nullptr;
}
inline const char* ScriptOf(uint32_t cp) {
    const CodeRange* r = FindRange(kScriptRanges, ARRAYSIZE(kScriptRanges), cp);
    return r ? kScriptNames[r->value] : nullptr;
}
inline bool IsDecimal(uint32_t cp) { return FindRange(kDecimals, ARRAYSIZE(kDecimals), cp) != nullptr; }
inline bool IsSpace(uint32_t cp) { return FindRange(kSpaces, ARRAYSIZE(kSpaces), cp) != nullptr; }
inline bool IsWordChar(uint32_t cp) { return FindRange(kWordChars, ARRAYSIZE(kWordChars), cp) != nullptr; }
inline bool IsNumberSymbol(uint32_t cp) { return FindRange(kNumberSymbols, ARRAYSIZE(kNumberSymbols), cp) != nullptr; }

// The code point at text[i], and how many UTF-16 units it takes.
inline uint32_t CodePointAt(const wchar_t* text, size_t len, size_t i, size_t* units) {
    wchar_t c = text[i];
    if (IS_HIGH_SURROGATE(c) && i + 1 < len && IS_LOW_SURROGATE(text[i + 1])) {
        *units = 2;
        return 0x10000 + (((uint32_t)c - 0xD800) << 10) + ((uint32_t)text[i + 1] - 0xDC00);
    }
    *units = 1;
    return c;
}
// The code point that ends just before text[i]; 0 at the start.
inline uint32_t CodePointBefore(const wchar_t* text, size_t i) {
    if (i == 0) return 0;
    wchar_t c = text[i - 1];
    if (IS_LOW_SURROGATE(c) && i >= 2 && IS_HIGH_SURROGATE(text[i - 2]))
        return 0x10000 + (((uint32_t)text[i - 2] - 0xD800) << 10) + ((uint32_t)c - 0xDC00);
    return c;
}

// ---------------------------------------------------------------------------
// Numbers (the add-on's pipeline\numbers.py and numberStages.py)
// ---------------------------------------------------------------------------

// The next match of the add-on's NUMBER_RE in text[from, len), as finditer finds it: an optional sign that is not
// right after a digit, digits, then any number of (symbols, digits), where a digit is any Unicode decimal digit (\d)
// and the symbols are Latin-1 punctuation and symbols ("12,345", "5-3", "12:30" and "2×3" are one number each).
inline bool NextNumber(const wchar_t* t, size_t len, size_t from, size_t& start, size_t& end) {
    size_t units = 1, u = 1;
    for (size_t p = from; p < len; p += units) {
        uint32_t c = CodePointAt(t, len, p, &units);
        size_t d = ((c == L'+' || c == L'-') && !IsDecimal(CodePointBefore(t, p))) ? p + 1 : p;
        if (d >= len || !IsDecimal(CodePointAt(t, len, d, &u))) continue;
        size_t e = d;
        while (e < len && IsDecimal(CodePointAt(t, len, e, &u))) e += u;
        for (;;) {
            size_t k = e;
            while (k < len && IsNumberSymbol(t[k])) k++;
            if (k == e || k >= len || !IsDecimal(CodePointAt(t, len, k, &u))) break;
            e = k;
            while (e < len && IsDecimal(CodePointAt(t, len, e, &u))) e += u;
        }
        start = p;
        end = e;
        return true;
    }
    return false;
}

// The numbers of a text for its number language (_split_numbers_for_language): NUMBER_RE's matches, except that a
// sign right after a word character is a hyphen, as in "COVID-19", and stays with the text before it.
inline std::vector<std::pair<size_t, size_t>> NumbersForLanguage(const wchar_t* t, size_t len) {
    std::vector<std::pair<size_t, size_t>> out;
    size_t start = 0, end = 0;
    for (size_t from = 0; NextNumber(t, len, from, start, end); from = end) {
        if ((t[start] == L'+' || t[start] == L'-') && start > 0 && IsWordChar(CodePointBefore(t, start))) start++;
        out.push_back({ start, end });
    }
    return out;
}

// ---------------------------------------------------------------------------
// Languages
// ---------------------------------------------------------------------------

// "en_US", "zh-CN" -> "en", "zh" (WorldVoice's get_primary_language).
inline std::wstring PrimaryLanguage(const std::wstring& locale) {
    std::wstring p = locale.substr(0, locale.find_first_of(L"-_"));
    for (wchar_t& c : p) c = (wchar_t)towlower(c);
    return p;
}

inline std::wstring LanguageOfLcid(LCID lcid) {
    wchar_t name[LOCALE_NAME_MAX_LENGTH] = {};
    if (!LCIDToLocaleName(lcid, name, LOCALE_NAME_MAX_LENGTH, 0)) return std::wstring();
    return PrimaryLanguage(name);
}

// "zh" -> "Chinese"
inline std::wstring LanguageName(const std::wstring& code) {
    wchar_t name[128] = {};
    if (GetLocaleInfoEx(code.c_str(), LOCALE_SENGLISHLANGUAGENAME, name, ARRAYSIZE(name)) > 0 && name[0]) return name;
    return code;
}

// The languages a script can be, in WorldVoice's order; empty for a script with none.
inline std::vector<std::wstring> ScriptLanguageList(const char* script) {
    std::vector<std::wstring> out;
    for (const ScriptLanguages& s : kScriptLanguages) {
        if (strcmp(s.script, script) != 0) continue;
        std::wstring cur;
        for (const char* p = s.languages;; p++) {
            if (*p == ' ' || *p == 0) { if (!cur.empty()) out.push_back(cur); cur.clear(); if (!*p) break; }
            else cur += (wchar_t)*p;
        }
        break;
    }
    return out;
}

// The scripts Windows says a locale is written in (LOCALE_SSCRIPTS, ISO 15924 codes: "ms-MY" -> "Latn;"), by the
// script table's names. Every code Windows gives for one of its languages is here (checked 2026-11-28, 912 locales),
// but Hans, Hant, Jpan and Kore, which Windows gives together with the scripts they are made of (Hani, Hira, Kana,
// Hang); a code not here is left out.
struct IsoScript { const wchar_t* code; const char* script; };
static const IsoScript kIsoScripts[] = {
    { L"Adlm", "Adlam" }, { L"Arab", "Arabic" }, { L"Armn", "Armenian" }, { L"Beng", "Bengali" }, { L"Bopo", "Bopomofo" },
    { L"Cakm", "Chakma" }, { L"Cans", "Canadian_Aboriginal" }, { L"Cher", "Cherokee" }, { L"Cyrl", "Cyrillic" },
    { L"Deva", "Devanagari" }, { L"Ethi", "Ethiopic" }, { L"Geor", "Georgian" }, { L"Grek", "Greek" },
    { L"Gujr", "Gujarati" }, { L"Guru", "Gurmukhi" }, { L"Hang", "Hangul" }, { L"Hani", "Han" }, { L"Hebr", "Hebrew" },
    { L"Hira", "Hiragana" }, { L"Java", "Javanese" }, { L"Kana", "Katakana" }, { L"Khmr", "Khmer" },
    { L"Knda", "Kannada" }, { L"Laoo", "Lao" }, { L"Latn", "Latin" }, { L"Mlym", "Malayalam" }, { L"Mong", "Mongolian" },
    { L"Mymr", "Myanmar" }, { L"Nkoo", "Nko" }, { L"Olck", "Ol_Chiki" }, { L"Orya", "Oriya" }, { L"Sinh", "Sinhala" },
    { L"Syrc", "Syriac" }, { L"Taml", "Tamil" }, { L"Telu", "Telugu" }, { L"Tfng", "Tifinagh" }, { L"Thaa", "Thaana" },
    { L"Thai", "Thai" }, { L"Tibt", "Tibetan" }, { L"Vaii", "Vai" }, { L"Yiii", "Yi" },
};
inline std::vector<const char*> ScriptsOfLocale(const std::wstring& locale) {
    std::vector<const char*> out;
    wchar_t codes[256] = {};
    if (GetLocaleInfoEx(locale.c_str(), LOCALE_SSCRIPTS, codes, ARRAYSIZE(codes)) <= 0) return out;
    for (const wchar_t* p = codes; *p;) {
        const wchar_t* semi = wcschr(p, L';');
        std::wstring code(p, semi ? (size_t)(semi - p) : wcslen(p));
        for (const IsoScript& s : kIsoScripts) if (code == s.code) { out.push_back(s.script); break; }
        if (!semi) break;
        p = semi + 1;
    }
    return out;
}

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------

// A string value; false when it is not there (an empty one is there).
inline bool ReadString(HKEY root, const wchar_t* key, const wchar_t* name, std::wstring& out) {
    wchar_t buf[1024];
    DWORD size = sizeof(buf);
    if (RegGetValueW(root, key, name, RRF_RT_REG_SZ, nullptr, buf, &size) != ERROR_SUCCESS) return false;
    out = buf;
    return true;
}
inline std::wstring ReadString(HKEY root, const wchar_t* key, const wchar_t* name) {
    std::wstring v;
    ReadString(root, key, name, v);
    return v;
}
inline bool ReadDword(HKEY root, const wchar_t* key, const wchar_t* name, DWORD& out) {
    DWORD v = 0, size = sizeof(v);
    if (RegGetValueW(root, key, name, RRF_RT_REG_DWORD, nullptr, &v, &size) != ERROR_SUCCESS) return false;
    out = v;
    return true;
}

// A language's adjustments to the speaking program's rate, pitch and volume, each 0..100; 50 = none.
struct Adjustment {
    int rate = 50, pitch = 50, volume = 50;
    bool None() const { return rate == 50 && pitch == 50 && volume == 50; }
};
inline int ClampPercent(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
inline int ClampFactor(DWORD v) { return v > 1000 ? 1000 : (int)v; }   // a wait factor: its pause in ms, 0..1000

// The number languages that are not a language (the add-on's numberLanguage.py): numbers read in the language of the
// text around them (the add-on's default), or in the main language (the language the program marks, or the main voice's;
// the default here, user request).
static const wchar_t* const kNumbersFollow = L"default";
static const wchar_t* const kNumbersMain = L"main";

struct Settings {
    std::wstring mainLanguage, latinLanguage = L"en", hanLanguage = L"zh", arabicLanguage = L"ar";   // main: none saved is empty (StartingLanguage)
    std::wstring cyrillicLanguage = L"ru", devanagariLanguage = L"hi";
    // Scripts several languages share that the add-on has no setting for (user request, 2026-11-28); each defaults to
    // the script's language in the add-on's table, and, where it has none, Ethiopic to Amharic and Tifinagh to
    // Standard Moroccan Tamazight. A default only counts while that language has a voice.
    std::wstring bengaliLanguage = L"bn", ethiopicLanguage = L"am", hebrewLanguage = L"he", tibetanLanguage = L"bo";
    std::wstring tifinaghLanguage = L"zgh";
    std::wstring numberLanguage = kNumbersMain;      // number_language: kNumbersMain, kNumbersFollow or a language
    std::map<std::wstring, std::wstring> voices;     // language -> token id, or kNoVoice
    std::map<std::wstring, Adjustment> adjustments;  // language -> its adjustments
    // WorldVoice's number stages and punctuation pauses (its pipeline settings of the same names, version 7.0)
    std::wstring numberMode = L"value";              // number_mode: none, value or number
    int groupSize = 0;                               // group_size, 0 (no groups) up
    int numberWaitFactor = 0;                        // number_wait_factor, in ms (the add-on: 10, times its global one)
    bool punctuationPause = true;                    // punctuation_pause_enabled
    int punctuationWaitFactor = 0;                   // punctuation_wait_factor, in ms
    bool removePunctuation = false;                  // remove_punctuation_characters
    std::wstring punctuationCharacters;              // punctuation_pause_characters, as typed (none by default)
    std::set<std::string> savedScripts;              // the scripts whose language is saved (VoiceMap::PickFor)

    // A wait factor is its pause, in ms (the add-on multiplies it by a global wait factor; not here, user request).
    int NumberWaitMs() const { return numberWaitFactor; }
    int PunctuationWaitMs() const { return punctuationWaitFactor; }

    Adjustment AdjustmentFor(const std::wstring& lang) const {
        auto it = adjustments.find(PrimaryLanguage(lang));
        return it == adjustments.end() ? Adjustment() : it->second;
    }

    void Read() {
        *this = Settings();
        auto str = [](const wchar_t* name, std::wstring& out) { std::wstring v = ReadString(HKEY_CURRENT_USER, kSettingsKey, name); if (!v.empty()) out = PrimaryLanguage(v); };
        str(L"MainLanguage", mainLanguage);
        auto script = [&](const char* name, const wchar_t* value, std::wstring& out) {
            std::wstring v = ReadString(HKEY_CURRENT_USER, kSettingsKey, value);
            if (!v.empty()) { out = PrimaryLanguage(v); savedScripts.insert(name); }
        };
        script("Latin", L"LatinLanguage", latinLanguage);
        script("Han", L"HanLanguage", hanLanguage);
        script("Arabic", L"ArabicLanguage", arabicLanguage);
        script("Cyrillic", L"CyrillicLanguage", cyrillicLanguage);
        script("Devanagari", L"DevanagariLanguage", devanagariLanguage);
        script("Bengali", L"BengaliLanguage", bengaliLanguage);
        script("Ethiopic", L"EthiopicLanguage", ethiopicLanguage);
        script("Hebrew", L"HebrewLanguage", hebrewLanguage);
        script("Tibetan", L"TibetanLanguage", tibetanLanguage);
        script("Tifinagh", L"TifinaghLanguage", tifinaghLanguage);
        DWORD d = 0;
        std::wstring numbers;
        if (ReadString(HKEY_CURRENT_USER, kSettingsKey, L"NumberLanguage", numbers) && !numbers.empty())
            numberLanguage = (numbers == kNumbersFollow || numbers == kNumbersMain) ? numbers : PrimaryLanguage(numbers);
        std::wstring mode;      // any other mode reads as value (_number_mode)
        if (ReadString(HKEY_CURRENT_USER, kSettingsKey, L"NumberMode", mode) && (mode == L"none" || mode == L"number")) numberMode = mode;
        if (ReadDword(HKEY_CURRENT_USER, kSettingsKey, L"NumberGroupSize", d) && d <= 2147483647) groupSize = (int)d;   // else 0
        if (ReadDword(HKEY_CURRENT_USER, kSettingsKey, L"NumberWaitFactor", d)) numberWaitFactor = ClampFactor(d);
        if (ReadDword(HKEY_CURRENT_USER, kSettingsKey, L"PunctuationPause", d)) punctuationPause = d != 0;
        if (ReadDword(HKEY_CURRENT_USER, kSettingsKey, L"PunctuationWaitFactor", d)) punctuationWaitFactor = ClampFactor(d);
        if (ReadDword(HKEY_CURRENT_USER, kSettingsKey, L"RemovePunctuation", d)) removePunctuation = d != 0;
        ReadString(HKEY_CURRENT_USER, kSettingsKey, L"PunctuationCharacters", punctuationCharacters);
        HKEY k;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, kVoicesKey, 0, KEY_READ, &k) == ERROR_SUCCESS) {
            for (DWORD i = 0;; i++) {
                wchar_t name[128], data[1024];
                DWORD nameLen = ARRAYSIZE(name), dataSize = sizeof(data), type = 0;
                if (RegEnumValueW(k, i, name, &nameLen, nullptr, &type, (BYTE*)data, &dataSize) != ERROR_SUCCESS) break;
                if (type == REG_SZ && name[0]) voices[PrimaryLanguage(name)] = data;
            }
            RegCloseKey(k);
        }
        if (RegOpenKeyExW(HKEY_CURRENT_USER, kAdjustmentsKey, 0, KEY_READ, &k) == ERROR_SUCCESS) {
            for (DWORD i = 0;; i++) {
                wchar_t name[128];
                DWORD nameLen = ARRAYSIZE(name);
                if (RegEnumKeyExW(k, i, name, &nameLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
                std::wstring sub = std::wstring(kAdjustmentsKey) + L"\\" + name;
                Adjustment a;
                DWORD v = 0;
                // An older save's whole steps become the same rate, pitch or volume on the 0..100 scale.
                if (ReadDword(HKEY_CURRENT_USER, sub.c_str(), L"RatePercent", v)) a.rate = ClampPercent((int)v);
                else if (ReadDword(HKEY_CURRENT_USER, sub.c_str(), L"Rate", v)) a.rate = ClampPercent((int)v * 5 + 50);
                if (ReadDword(HKEY_CURRENT_USER, sub.c_str(), L"PitchPercent", v)) a.pitch = ClampPercent((int)v);
                else if (ReadDword(HKEY_CURRENT_USER, sub.c_str(), L"Pitch", v)) a.pitch = ClampPercent((int)v * 2 + 50);
                if (ReadDword(HKEY_CURRENT_USER, sub.c_str(), L"VolumePercent", v)) a.volume = ClampPercent((int)v);
                else if (ReadDword(HKEY_CURRENT_USER, sub.c_str(), L"Volume", v)) a.volume = ClampPercent((int)v * 5 + 50);
                if (!a.None()) adjustments[PrimaryLanguage(name)] = a;
            }
            RegCloseKey(k);
        }
    }

    // The language chosen for a script with a setting (WorldVoice's SCRIPT_CONFIG_KEYS, plus Bengali, Ethiopic,
    // Hebrew, Tibetan and Tifinagh), or empty.
    std::wstring ConfiguredFor(const char* script) const {
        if (!strcmp(script, "Latin")) return latinLanguage;
        if (!strcmp(script, "Han")) return hanLanguage;
        if (!strcmp(script, "Arabic")) return arabicLanguage;
        if (!strcmp(script, "Cyrillic")) return cyrillicLanguage;
        if (!strcmp(script, "Devanagari")) return devanagariLanguage;
        if (!strcmp(script, "Bengali")) return bengaliLanguage;
        if (!strcmp(script, "Ethiopic")) return ethiopicLanguage;
        if (!strcmp(script, "Hebrew")) return hebrewLanguage;
        if (!strcmp(script, "Tibetan")) return tibetanLanguage;
        if (!strcmp(script, "Tifinagh")) return tifinaghLanguage;
        return std::wstring();
    }
};

// ---------------------------------------------------------------------------
// Installed voices
// ---------------------------------------------------------------------------

struct VoiceInfo {
    std::wstring id;                        // token id, as SAPI's SpObjectToken::SetId takes it
    std::wstring name;
    std::vector<std::wstring> languages;    // primary language codes, from Attributes\Language
    std::vector<std::wstring> locales;      // the full locale names, such as "en-AU"
};

// Every SAPI 5 voice registered for this process's bitness, machine-wide then per user, except WorldVoice itself.
inline std::vector<VoiceInfo> ListVoices() {
    std::vector<VoiceInfo> out;
    static const wchar_t* tokens = L"SOFTWARE\\Microsoft\\Speech\\Voices\\Tokens";
    struct Root { HKEY key; const wchar_t* prefix; } roots[] = {
        { HKEY_LOCAL_MACHINE, L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices\\Tokens\\" },
        { HKEY_CURRENT_USER, L"HKEY_CURRENT_USER\\SOFTWARE\\Microsoft\\Speech\\Voices\\Tokens\\" },
    };
    for (const Root& r : roots) {
        HKEY k;
        if (RegOpenKeyExW(r.key, tokens, 0, KEY_READ, &k) != ERROR_SUCCESS) continue;
        for (DWORD i = 0;; i++) {
            wchar_t sub[256];
            DWORD subLen = ARRAYSIZE(sub);
            if (RegEnumKeyExW(k, i, sub, &subLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
            std::wstring path = std::wstring(tokens) + L"\\" + sub;
            std::wstring clsid = ReadString(r.key, path.c_str(), L"CLSID");
            if (clsid.empty() || _wcsicmp(clsid.c_str(), kClsidText) == 0) continue;
            VoiceInfo v;
            v.id = r.prefix + std::wstring(sub);
            std::wstring attrs = path + L"\\Attributes";
            v.name = ReadString(r.key, attrs.c_str(), L"Name");
            if (v.name.empty()) v.name = ReadString(r.key, path.c_str(), nullptr);
            if (v.name.empty()) v.name = sub;
            std::wstring langs = ReadString(r.key, attrs.c_str(), L"Language");
            size_t pos = 0;
            while (pos <= langs.size()) {
                size_t semi = langs.find(L';', pos);
                std::wstring hex = langs.substr(pos, semi == std::wstring::npos ? std::wstring::npos : semi - pos);
                wchar_t locale[LOCALE_NAME_MAX_LENGTH] = {};
                if (!hex.empty() && LCIDToLocaleName((LCID)wcstoul(hex.c_str(), nullptr, 16), locale, LOCALE_NAME_MAX_LENGTH, 0)) {
                    std::wstring code = PrimaryLanguage(locale);
                    if (std::find(v.languages.begin(), v.languages.end(), code) == v.languages.end()) v.languages.push_back(code);
                    v.locales.push_back(locale);
                }
                if (semi == std::wstring::npos) break;
                pos = semi + 1;
            }
            out.push_back(v);
        }
        RegCloseKey(k);
    }
    return out;
}

// A good voice for a language when none was chosen: Windows' default SAPI 5 voice if it speaks the language, else
// a voice of the language's main locale (English: en-US, Chinese: zh-CN, Arabic: ar-SA), else the first one.
inline std::wstring AutomaticVoice(const std::vector<VoiceInfo>& voices, const std::wstring& lang) {
    std::wstring defaultId = ReadString(HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Speech\\Voices", L"DefaultTokenId");
    wchar_t mainLocale[LOCALE_NAME_MAX_LENGTH] = {};
    ResolveLocaleName(lang.c_str(), mainLocale, LOCALE_NAME_MAX_LENGTH);
    const VoiceInfo* first = nullptr;
    const VoiceInfo* main = nullptr;
    for (const VoiceInfo& v : voices) {
        if (std::find(v.languages.begin(), v.languages.end(), lang) == v.languages.end()) continue;
        if (!defaultId.empty() && _wcsicmp(v.id.c_str(), defaultId.c_str()) == 0) return v.id;
        if (!first) first = &v;
        if (!main && mainLocale[0])
            for (const std::wstring& l : v.locales) if (_wcsicmp(l.c_str(), mainLocale) == 0) { main = &v; break; }
    }
    return main ? main->id : (first ? first->id : std::wstring());
}

// Whether an installed voice speaks the language.
inline bool Installed(const std::vector<VoiceInfo>& voices, const std::wstring& lang) {
    std::wstring p = PrimaryLanguage(lang);
    for (const VoiceInfo& v : voices) if (std::find(v.languages.begin(), v.languages.end(), p) != v.languages.end()) return true;
    return false;
}

// Windows' default SAPI 5 voice, else an American English voice, else the first one.
inline const VoiceInfo* WindowsVoice(const std::vector<VoiceInfo>& voices) {
    std::wstring defaultId = ReadString(HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Speech\\Voices", L"DefaultTokenId");
    const VoiceInfo* v = nullptr;
    for (const VoiceInfo& x : voices) if (_wcsicmp(x.id.c_str(), defaultId.c_str()) == 0) v = &x;
    if (!v) { std::wstring id = AutomaticVoice(voices, L"en"); for (const VoiceInfo& x : voices) if (x.id == id) v = &x; }
    if (!v && !voices.empty()) v = &voices[0];
    return v;
}

// The main language when none is saved, or no installed voice speaks the saved one (user request, 2026-11-02): the
// language Windows is displayed in, else, with no voice for that, the language of Windows' default voice.
inline std::wstring StartingLanguage(const std::vector<VoiceInfo>& voices) {
    std::wstring windows = LanguageOfLcid(GetUserDefaultUILanguage());
    if (Installed(voices, windows)) return windows;
    const VoiceInfo* v = WindowsVoice(voices);
    return v && !v->languages.empty() ? v->languages[0] : windows;
}

// Which voice reads each language: the languages a voice was chosen for (WorldVoice switches to no other), and the
// main language. A main language with no voice chosen follows Windows (user request, 2026-11-02), whatever language it
// is: WindowsVoice takes its place, in that language if it speaks it, else in its own. A voice chosen for that language
// still reads it, so that one sentence is not read by two voices of a language. With no voice chosen at all this voice
// reads everything.
class VoiceMap {
public:
    void Build(const Settings& s, const std::vector<VoiceInfo>& voices) {
        Choose(s, voices);
        FindScripts(voices);
    }
    const std::set<std::wstring>& Languages() const { return m_languages; }      // WorldVoice's availableLanguages
    bool Has(const std::wstring& lang) const { return m_languages.count(PrimaryLanguage(lang)) != 0; }
    std::wstring VoiceFor(const std::wstring& lang) const {
        auto it = m_voices.find(PrimaryLanguage(lang));
        return it == m_voices.end() ? std::wstring() : it->second;
    }
    const std::wstring& MainLanguage() const { return m_main; }

    // The language of a script with a setting, as its box keeps it (user request, 2026-12-15): the one saved, while it
    // has a voice; none saved, the script's default (English for Latin ...) while it has one; else the first of the
    // script's languages with a voice, by name. The configuration program saves it, so it then stays, whatever voices
    // come later or whichever is the main language, until another is chosen or it loses its voice. Empty for a script
    // with no setting, or none of whose languages has a voice.
    std::wstring PickFor(const Settings& s, const char* script) const {
        std::wstring fallback = Settings().ConfiguredFor(script);
        if (fallback.empty()) return std::wstring();
        std::vector<std::wstring> withVoice;
        for (const std::wstring& l : ScriptLanguages(script))
            if (Has(l) && std::find(withVoice.begin(), withVoice.end(), l) == withVoice.end()) withVoice.push_back(l);
        if (withVoice.empty()) return std::wstring();
        auto has = [&](const std::wstring& l) { return std::find(withVoice.begin(), withVoice.end(), PrimaryLanguage(l)) != withVoice.end(); };
        bool saved = s.savedScripts.count(script) != 0;
        std::wstring chosen = s.ConfiguredFor(script);
        if (saved && has(chosen)) return PrimaryLanguage(chosen);
        if (!saved && has(fallback)) return fallback;
        std::sort(withVoice.begin(), withVoice.end(), [](const std::wstring& a, const std::wstring& b) { return LanguageName(a) < LanguageName(b); });
        return withVoice.front();
    }

    // The languages a script can be: the add-on's (SCRIPT_LANGUAGES), in its order, then the languages with a voice
    // that Windows says are written in that script and the add-on leaves out, by code (user request, 2026-11-28: the
    // add-on's Latin languages leave out Malay, among others, whose text then never reached its voice).
    std::vector<std::wstring> ScriptLanguages(const char* script) const {
        std::vector<std::wstring> out = ScriptLanguageList(script);
        auto it = m_scripts.find(script);
        if (it != m_scripts.end()) out.insert(out.end(), it->second.begin(), it->second.end());
        return out;
    }

private:
    // The scripts of each language with a voice, as Windows has them for the locales that voice speaks it in: a
    // voice of "sr-Latn-RS" makes Serbian a Latin language, one of "hi-IN" leaves Hindi Devanagari only.
    void FindScripts(const std::vector<VoiceInfo>& voices) {
        m_scripts.clear();
        for (const auto& kv : m_voices) {
            const VoiceInfo* v = nullptr;
            for (const VoiceInfo& x : voices) if (_wcsicmp(x.id.c_str(), kv.second.c_str()) == 0) { v = &x; break; }
            if (!v) continue;
            for (const std::wstring& locale : v->locales) {
                if (PrimaryLanguage(locale) != kv.first) continue;
                for (const char* script : ScriptsOfLocale(locale)) {
                    std::vector<std::wstring> known = ScriptLanguageList(script);
                    std::vector<std::wstring>& added = m_scripts[script];
                    if (std::find(known.begin(), known.end(), kv.first) == known.end() &&
                        std::find(added.begin(), added.end(), kv.first) == added.end())
                        added.push_back(kv.first);
                }
            }
        }
    }

    void Choose(const Settings& s, const std::vector<VoiceInfo>& voices) {
        m_voices.clear();
        m_languages.clear();
        m_main.clear();
        for (const auto& kv : s.voices)
            if (kv.second != kNoVoice && Find(voices, kv.second)) { m_languages.insert(kv.first); m_voices[kv.first] = kv.second; }
        m_chosen = m_languages;
        std::wstring wanted = PrimaryLanguage(s.mainLanguage);
        if (!Installed(voices, wanted)) wanted = StartingLanguage(voices);
        if (m_chosen.count(wanted)) { m_main = wanted; return; }
        const VoiceInfo* v = WindowsVoice(voices);
        if (!v || v->languages.empty()) {
            if (!m_chosen.empty()) m_main = *m_chosen.begin();
            return;
        }
        bool speaksIt = std::find(v->languages.begin(), v->languages.end(), wanted) != v->languages.end();
        m_main = speaksIt ? wanted : v->languages[0];
        if (!m_chosen.count(m_main)) { m_languages.insert(m_main); m_voices[m_main] = v->id; }
    }

    static bool Find(const std::vector<VoiceInfo>& voices, const std::wstring& id) {
        for (const VoiceInfo& v : voices) if (_wcsicmp(v.id.c_str(), id.c_str()) == 0) return true;
        return false;
    }
    std::set<std::wstring> m_languages, m_chosen;
    std::map<std::wstring, std::wstring> m_voices;
    std::map<std::string, std::vector<std::wstring>> m_scripts;     // script -> its languages the add-on leaves out
    std::wstring m_main;
};

// ---------------------------------------------------------------------------
// Language detection (WorldVoice's LanguageDetector)
// ---------------------------------------------------------------------------

class Detector {
public:
    Detector(const Settings& s, const VoiceMap& map) : m_settings(s), m_map(map) {}

    // _covers: the language is one of the script's and has a voice
    bool Covers(const std::wstring& lang, const std::vector<std::wstring>& candidates) const {
        std::wstring p = PrimaryLanguage(lang);
        return std::find(candidates.begin(), candidates.end(), p) != candidates.end() && m_map.Has(p);
    }

    // find_language_for_script: the current language, the base language, the configured one, then the first with a
    // voice; the current language if none has a voice. The candidates are the add-on's and those Windows adds
    // (VoiceMap::ScriptLanguages).
    std::wstring LanguageForScript(const char* script, const std::wstring& current, const std::wstring& base) const {
        std::vector<std::wstring> candidates = m_map.ScriptLanguages(script);
        if (candidates.empty() || Covers(current, candidates)) return current;
        if (!base.empty() && Covers(base, candidates)) return base;
        // the configured one: the language its box keeps (VoiceMap::PickFor), which always has a voice
        std::wstring configured = m_map.PickFor(m_settings, script);
        if (!configured.empty()) return configured;
        for (const std::wstring& c : candidates) if (m_map.Has(c)) return c;
        return current;
    }

    // _script_language: the language for a character by its script; the current language for one of no script of its
    // own (Common, Inherited or unknown).
    std::wstring ScriptLanguage(uint32_t cp, const std::wstring& current, const std::wstring& base) const {
        const char* script = ScriptOf(cp);
        if (!script || !strcmp(script, "Common") || !strcmp(script, "Inherited")) return current;
        return LanguageForScript(script, current, base);
    }

    // _language_for_character (the add-on's 7.1). When numbers follow the text around them, a decimal digit of a
    // script of its own, a Devanagari or an Arabic-Indic one, goes by the rule of its script's letters, as a voice of
    // another script may not read it; 0-9 and the full-width digits are Common, and stay in the current run. Every
    // other number language puts each number in its own language (NumberLanguageAt), and there a digit of any script
    // stays in the run.
    std::wstring LanguageForCharacter(uint32_t cp, const std::wstring& current, const std::wstring& base) const {
        if (IsDecimal(cp) && m_settings.numberLanguage != kNumbersFollow) return current;
        return ScriptLanguage(cp, current, base);
    }

    // process_for_spelling's choice for one character; base is the language spelling starts in. A digit is spelled in
    // the number language (_spelling_language_for_digit), or, when numbers follow the text, as it is read.
    std::wstring LanguageForSpelling(uint32_t cp, const std::wstring& current, const std::wstring& base) const {
        if (IsSpace(cp)) return base;
        const std::wstring& n = m_settings.numberLanguage;
        if (IsDecimal(cp) && n != kNumbersFollow) {
            if (n != kNumbersMain && m_map.Has(n)) return n;
            return base;
        }
        return ScriptLanguage(cp, current, base);
    }

    // The language a number is read in, where the language in force is inForce (detect_with_number_language, and
    // inject_numbers for a language): empty when numbers follow the text around them. A number language with no voice
    // is read by the main language's voice, in the main language, as spelled digits are (user request, 2026-11-02: the
    // list offers every language with an installed voice, chosen or not).
    std::wstring NumberLanguageAt(const std::wstring& inForce) const {
        const std::wstring& n = m_settings.numberLanguage;
        if (n == kNumbersFollow) return std::wstring();
        if (n == kNumbersMain) return inForce;
        return m_map.Has(n) ? n : m_map.MainLanguage();
    }

    // Whether two languages are read alike: the add-on keeps a language switch only where the voice changes
    // (deduplicate_language_command). A voice can also be chosen for two languages here, as Eloquence, one voice with
    // many languages, can (user report, 2026-11-02: its numbers stayed in the text's language), and it reads each of
    // them in that language: those two are not alike. A language with no voice is read as the main language.
    bool ReadAlike(const std::wstring& a, const std::wstring& b) const {
        const std::wstring& main = m_map.MainLanguage();
        return PrimaryLanguage(m_map.Has(a) ? a : main) == PrimaryLanguage(m_map.Has(b) ? b : main);
    }

private:
    const Settings& m_settings;
    const VoiceMap& m_map;
};

}  // namespace wv
