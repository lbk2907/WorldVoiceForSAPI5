# WorldVoice for SAPI 5

One SAPI 5 voice, named **WorldVoice**, that reads each part of a text with the voice chosen for its language: Chinese
with a Chinese voice, English with an English voice, and so on, switching in the middle of a sentence when the text
does. It splits a text the way the [WorldVoice NVDA add-on](https://github.com/tsengwoody/WorldVoice) by Tseng Woody
does, and so brings that add-on's voice switching to every SAPI 5 program, 64-bit or 32-bit, with the add-on's number
mode and pauses at punctuation.

WorldVoice has no voice of its own: it speaks through the SAPI 5 voices already installed on the computer. Voices of
other kinds (Windows' OneCore voices, for example) are not used.

Version 1.0, by Loh Boon Keat. Free software under the GNU General Public License version 2 (see [Licence](#licence)).

Made entirely by vibe coding, with Claude Opus 5.5 at ultracode effort.

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Installing](#installing)
- [Getting started](#getting-started)
- [How WorldVoice splits a text](#how-worldvoice-splits-a-text)
- [Numbers and punctuation](#numbers-and-punctuation)
- [The configuration program](#the-configuration-program)
- [How it sounds](#how-it-sounds)
- [Where the settings are kept](#where-the-settings-are-kept)
- [The debug log](#the-debug-log)
- [What the setup installs](#what-the-setup-installs)
- [Building](#building)
- [What is in this repository](#what-is-in-this-repository)
- [Where it comes from](#where-it-comes-from)
- [Licence](#licence)
- [Credits](#credits)

## Features

- **Switches voices by language, mid-sentence**, with the WorldVoice add-on's own rules: its language detection
  (version 7.0, and 7.1's rule for the digits of a script), ported rule for rule, and its table of the Unicode script
  of every character.
- **Works in every SAPI 5 program**, 64-bit and 32-bit: screen readers such as NVDA (through its SAPI 5 driver),
  reading programs, and anything else that speaks with SAPI 5.
- **A voice, rate, pitch and volume for each language**, set in a configuration program; every change is used from the
  next sentence, also in programs already speaking.
- **The add-on's number mode and pauses at punctuation**: numbers read as values, digit by digit or in groups, pauses
  between numbers, and pauses at the punctuation of your choosing, with the marks left out if you like.
- **Follows the speaking program**: text the program marks with a language (NVDA's automatic language switching, a
  `<lang>` tag in SAPI's XML) and spelled text go the way the add-on sends them.
- **Smooth switching**: each voice's silence before and after it speaks is cut to a natural pause, so changing
  language does not stop the flow.
- **One sound format**: 16-bit mono at the highest rate of the voices chosen, each voice converted up to it with a
  high-quality filter, so every voice keeps its own quality.
- **Follows the text as it is read**: word positions and bookmarks refer to the program's own text, and interrupting
  stops the voice at once.
- **Screen reader friendly configuration program**: plain tabs (Ctrl+Tab and Ctrl+Shift+Tab switch them), and no
  wall of text read out on opening.
- **An optional debug log** of how each text was split and read.

## Requirements

- Windows 10 or 11, 64-bit.
- SAPI 5 voices for the languages you want to hear.

## Installing

1. Get `WorldVoice for SAPI 5 Setup.exe`: the latest release's setup downloads straight from
   <https://github.com/lbk2907/WorldVoiceForSAPI5/releases/latest/download/WorldVoice.for.SAPI.5.Setup.exe> (every
   release is on the [Releases page](https://github.com/lbk2907/WorldVoiceForSAPI5/releases)), or build it yourself
   (see [Building](#building)).
2. Run it. It needs administrator rights. It offers a Start Menu shortcut and a desktop shortcut to the configuration
   program.

To uninstall, use Windows Settings, Apps, Installed apps, "WorldVoice for SAPI 5". That removes the files and the
voice's registration. The settings stay (see [Where the settings are kept](#where-the-settings-are-kept)); the
configuration program's "Reset all to default" clears them first if you want them gone.

## Getting started

1. Install SAPI 5 voices for the languages you want to hear.
2. Install WorldVoice (see [Installing](#installing)).
3. Open WorldVoice's configuration program (the "WorldVoice" shortcut, or `WorldVoiceConfig.exe` in the install
   folder). On the Voices tab, choose a voice for each language. A language left at None is not switched to.
4. Choose the voice "WorldVoice" in the program that speaks. In NVDA: Speech settings, Synthesizer "Microsoft Speech
   API version 5", Voice "WorldVoice".

Until a voice is chosen for at least one language, one voice reads everything: Windows' default SAPI 5 voice, else an
American English voice, else the first voice installed. The same voice stands in for a main language with no voice
chosen (see [The configuration program](#the-configuration-program)).

Every change in the configuration program is saved at once (there is no Apply button) and used from the voice's next
sentence, also in programs already speaking with it.

## How WorldVoice splits a text

Each character's script (its writing system) decides its language:

- **A script that belongs to one language** goes to it: Hiragana and Katakana to Japanese, Hangul to Korean, Thai to
  Thai, Greek to Greek, and so on for Armenian, Bopomofo (Chinese), Georgian, Gujarati, Gurmukhi (Punjabi), Kannada,
  Khmer, Lao, Malayalam, Mongolian, Myanmar, Oriya, Sinhala, Tamil and Telugu.
- **A script that several languages share** (Latin, Cyrillic, Arabic, Devanagari, the Chinese characters that
  Chinese, Japanese and Korean all use, and Bengali, Ethiopic, Hebrew, Tibetan and Tifinagh): while the text around
  it is already in one of that script's languages that has a voice, it stays in that language (kanji in Japanese text
  are read in Japanese). Otherwise it goes to the main language (or the program's marked one) when that is one of the
  script's languages with a voice; else to the language chosen for that script on the General tab, when that
  language has a voice; else to the first of the script's languages that has one.
- **A script's languages** are the add-on's, in its order (47 for Latin, 11 for Cyrillic, 4 each for Arabic and
  Devanagari, Chinese, Japanese and Korean for the Chinese characters, one for most other scripts), and after them
  every language with a voice chosen that Windows says is written in that script and the add-on leaves out (user
  request). The add-on's lists leave out many languages, Malay, Filipino, Irish and Maltese among the Latin ones,
  whose text then never went to their voice, not even with one of them as the main language; Windows knows the script
  of every language it has. It goes by the voice's own language and region: a voice of Serbian in Latin letters
  (sr-Latn-RS) makes Serbian a Latin language too, while a Hindi voice of India leaves Hindi a Devanagari language
  only. So Assamese goes with Bengali, Yiddish with Hebrew and Dzongkha with Tibetan, and Ethiopic (Amharic, Tigrinya
  and others) and Tifinagh (Tamazight), which the add-on has no languages for and leaves with the text around them,
  go to their voices too.
- **A language with no voice chosen** is never switched to: its text stays with the language around it.

Also:

- Spaces, punctuation and symbols stay with the text around them.
- **Numbers** follow the Number language setting. With "Follow main language" (the default here, user request; the
  add-on's default is the other) a number is read in the main language (or the program's marked one). With "Follow
  surrounding text language" it is read in the language of the text around it, and with a language chosen, in that
  language. With "Follow surrounding text language", digits of a script of their own, such as Devanagari "२०८१" and
  Arabic-Indic "١٢٣", go where that script's letters would go when the text around them is not in that script: in
  "abc ١٢٣" the Arabic voice reads "١٢٣", and "२०८१" on its own goes to the Devanagari voice, not the main voice,
  which may not read them (as the add-on does since its version 7.1; before, they stayed with the text around them).
  The digits 0 to 9 and full-width ones always stay with the text around them.
  A number is its digits, of any script (also
  full-width digits such as "１２" and Arabic-Indic ones such as "١٢"), with any punctuation and symbols of Latin-1
  between them: "12,345", "5-3", "12:30" and "2×3" are one number each. A sign right after a letter or digit stays
  with the word, as the hyphen in "COVID-19"; after a space it belongs to the number, as in "-3". A number goes to
  another voice only where its language has a voice of its own: one read by the same voice as the text before it
  stays with that text. One voice chosen for two languages, as Eloquence with its many languages can be, reads each
  in its own language, so there the number is read in the number language too. After a number the detection starts again from the main (or marked) language.
- Text the program marks with a language (NVDA's automatic language switching, a `<lang>` tag in SAPI's XML) takes
  that language in place of the main language, and the detection carries on from it. When that language has no
  voice chosen, the main language's voice reads it.
- Spelled text (character by character) goes the same way, one character at a time; spaces go to the main language
  (or the program's marked one), and digits follow the Number language: the language around them (a digit of a script
  of its own going where that script's letters go), the main language, or the chosen language when it has a voice.

Languages that share a script cannot be told apart by it: Latin text in English text stays English, so a French word
in an English sentence is read by the English voice. Only text in a script of its own, or marked by the program,
switches.

## Numbers and punctuation

Before the text is split by language, WorldVoice does what the add-on (version 7.0, and its later number changes) does
with numbers and punctuation (the settings are on the configuration program's
[Numbers and punctuation tab](#numbers-and-punctuation-tab)).

**Pauses.** Each pause is its own wait factor, in milliseconds, from 0 to 1000: a number wait factor of 150 is a 150 ms
pause, whatever the punctuation wait factor is. A wait factor of 0 is a pause of 0 ms, which still parts the text
there. Both start at 0, so there are no pauses until you set them. The add-on also has a global wait factor that every
pause is multiplied by, and starts it and its number wait factor at 10. With only these two pauses here it would
only multiply them, so it is left out (user request).

**Number mode:**

- **Off**: numbers are left as they are.
- **Value** (the default): numbers as they are written, for the voice to read its own way, commas too, so a voice reads
  "1,234,567,890" as it does on its own. Only with a group size do the commas of a number written with thousands
  separators go first, and "12,345,678" is cut from "12345678"; only commas that make whole groups of three count:
  "1,234,5" and "a,1,234" stay as they are. The add-on takes them out without a group size too. WorldVoice for SAPI 5
  does not (user request): of 13 voices measured, none reads a number better without them, and some take half as long
  over it, no longer reading its value (Eloquence and VoiceText over "1,234", Microsoft's and iFlytek's over
  "1,234,567").
- **Number**: digit by digit, "12345" as "1 2 3 4 5" and "-123" as "-1 2 3". A symbol inside a number is read apart
  too ("12:30" as "1 2 : 3 0"). The voice gets all of it as one text, with no pauses between the digits.

**Group size**, in every mode: 0 (the default) leaves a number whole. Above 0, a number is cut from the left into
pieces of that many digits: with 3, "12345" reads as "123 45", or in Number mode as "1 2 3" and "4 5". A sign goes with
the first piece ("-1234" with 2 as "-12 34"), each symbol inside a number is a piece of its own, and between every two
pieces goes the number pause, even one of 0 ms, so that the voice reads each piece on its own.

With a number pause above 0, it also goes:

- with a group size, before and after a number with text next to it, and in place of the spaces between two numbers;
- in Number mode without a group size, only where two numbers would run together: in place of the spaces between them,
  and between a number that ends a text the program sends and one that starts the next.

Where it meets another pause (one the program asks for, or a pause at punctuation), only the longest stays.

- The add-on reads a symbol inside a number by its name, from NVDA's symbol tables ("12:30" as "1 2 colon 3 0"). A
  SAPI 5 voice has no such tables, so WorldVoice leaves the symbol for the voice to read, as the add-on does with a
  symbol NVDA has no name for.
- The add-on also sets a full stop right before or after a number apart with a space ("Room 101." as "Room 101 .").
  WorldVoice for SAPI 5 leaves that out, in every mode, by user request.

**Between numbers.** In every mode, Off too, a number pause above 0 also goes between two numbers that only spaces
separate ("1234 5678", with a no-break space too), and between two texts the program sends that are each a number.
When it puts these pauses in, the add-on also strips the spaces from both ends of every text the program sends;
WorldVoice keeps them, because SAPI joins the texts a voice gets, and words would run together.

**Pauses at punctuation.** With "Enable punctuation pause control" ticked (the default), WorldVoice pauses at the
punctuation pause characters you type (there are none until you do), for the punctuation wait factor's pause. Its
default, 0, gives a pause of 0 ms, which still parts the text there.

- Every character typed counts, a space too: type one, and every space is a pause point. Characters in a row ("?!",
  "...") are one pause point.
- A character with a digit after it is not a pause point ("12,500", "3.5").
- The pause comes only where text follows: later in the same text, or in the next text the program sends straight
  after it; not across a bookmark, nor across a change of rate, pitch, volume, language or spelling the program makes
  there (NVDA's commands); and never at the very end. With a number language chosen whose voice is not the main
  language's (or the program's marked one's), the switch to a number counts as such a change: a mark right before the
  number gets no pause, as in the add-on.
- Where the program already asks for a silence after a text, its silence takes the place of the pause at the text's
  end: they do not add up. Next to a pause before or after a number, only the longer one stays.

**Removing the marks.** With "Remove configured punctuation at pause points" ticked, the marks at those pause points
are left out of the text, so the voice neither reads them nor pauses on its own there. A mark at the very end stays. A
mark where the program asks for a silence is still left out. Where leaving out a mark empties what was between two
number pauses ("3.5" with a group size, with the full stop among the characters), only one of the two pauses stays.

WorldVoice gets the text after the program has made it ready: a mark a screen reader reads out as a word (NVDA at
punctuation level "all") arrives as that word, and is not a mark any more. Spelled text is left as it is.

Before the add-on's version 7.0, WorldVoice for SAPI 5 followed the add-on's master branch after version 6.2. Its Pair
mode and pair wait factor are gone: a group size of 2 reads the digits in pairs. A punctuation wait
factor set then now gives a shorter pause (it was 5 ms a step, at most 500 ms), and the punctuation pause characters,
which were the common marks unless you changed them, are now none unless you type them.

The add-on has since dropped its Group mode, as the group size now works in every mode: a Group mode saved earlier reads
as Value, with no groups until you set a group size. The configuration program used to save a group size of 3 for
everybody who changed any setting, where the add-on saves only what you change, so the setting has a new name here
(`NumberGroupSize`) and the old `GroupSize` is no longer read.

## The configuration program

It has four tabs. Ctrl+Tab and Ctrl+Shift+Tab move between them.

### General tab

- **Main language**: the language of the text, what WorldVoice reads in when nothing else decides. The list holds the
  same languages as the Voices tab, those your installed voices speak. You can choose one with no voice chosen: Windows'
  default SAPI 5 voice (in the Control Panel's Speech settings) then reads the main text and the numbers, and the
  languages that have a voice still switch. A voice chosen for the default voice's own language reads that language
  instead, so that one sentence is not read by two voices of a language. Give the main language a voice later and it
  takes over; set it back to None and the main language stays what you chose (user request). With nothing saved yet, or
  when no installed voice speaks the main language any more, WorldVoice follows the language Windows is displayed in,
  or, with no voice for that either, the language of Windows' default voice. The configuration program saves that when
  it next opens, and forgets the rest of what is no longer installed (user request): a number language no installed
  voice speaks goes back to "Follow main language", a chosen voice that has gone goes back to None, also with other
  voices of its language left, and a language with no voice left loses its rate, pitch and volume. If you install a
  voice again after that, you choose it again.
- **Language detection**: the language assumed for Latin, CJK, Arabic, Cyrillic, Devanagari, Bengali, Ethiopic,
  Hebrew, Tibetan and Tifinagh characters, for that script's text when the text around it is not already in one of
  the script's languages (see [How WorldVoice splits a text](#how-worldvoice-splits-a-text), which also says where a
  script's languages come from). Each list holds the script's languages that have a voice chosen, and is unavailable
  when there are none. The WorldVoice add-on offers the first five; Bengali, Ethiopic, Hebrew, Tibetan and Tifinagh
  are added here (user request): they are the other scripts that Windows has more than one language for. Until you
  choose, Bengali characters are Bangla, Ethiopic ones Amharic, Hebrew ones Hebrew, Tibetan ones Tibetan and Tifinagh
  ones Standard Moroccan Tamazight, each while that language has a voice chosen. CJK characters are Chinese unless you
  choose otherwise, where the add-on assumes Japanese (user request). Each list keeps one language, saved (user
  request): at first the script's usual one (English for Latin, Chinese for CJK) when it has a voice chosen, else the
  first in the list. It then stays, whatever voices are chosen later and whichever is the main language, until you
  choose another, or its language loses its voice (set to None, or uninstalled): the first in the list then takes its
  place. The add-on takes its setting while that language has a voice, else the first of the script's languages that has
  one, which can change as voices are chosen.
- **Number language**: the language numbers are read in: "Follow main language" (the default, user request), "Follow
  surrounding text language", or a language, from the same list as the Voices tab (user request). Numbers in a language
  with no voice chosen are read by the main language's voice, in the main language (see
  [How WorldVoice splits a text](#how-worldvoice-splits-a-text)). It replaces WorldVoice's earlier "Ignore numbers
  when detecting text language", as in the add-on's version 7.0; the earlier setting is not carried over.

### Voices tab

- **Languages and their voices**: every language an installed voice speaks, with its voice and its rate, pitch and
  volume adjustments.
- **Voice for the selected language**: None (the default: WorldVoice does not switch to that language), or one of the
  voices that speak it.
- **Rate**: from 0 to 100, as Pitch (user request): 50 (the default) is as the speaking program asks. It is added to the
  program's rate in SAPI's steps, five numbers to a step: 55 is one step faster, 100 ten steps, 0 ten steps slower.
  Each language has its own.
- **Volume**: from 0 to 100, as Pitch (user request): 50 (the default) is as the speaking program asks, 0 is silent and
  100 twice the program's volume, so it can also go above the program's. Each language has its own.
- A rate or volume set with an older version, from -10 to +10, keeps its sound: +1 shows as 55, -2 as 40.
- **Pitch**: from 0 to 100, as NVDA's pitch setting (user request): 50 (the default) is as the speaking program asks,
  100 goes up to the voice's highest pitch and 0 down to its lowest, whatever the voice's own range. It is added to the
  program's pitch, and stops at the voice's highest and lowest. A voice that follows only part of that scale stays where
  it is beyond it: Microsoft's David and Zira reach their highest at 70 and their lowest at 30, as they do with NVDA's
  own pitch setting. Each language has its own.
- **Keys on the Rate, Pitch and Volume sliders** (user request): the arrow keys move by 1, Page Up and Page Down by 5,
  Home goes to the highest value and End to the lowest. Pitch changes the sound at every second number and Rate at
  every fifth, because SAPI 5 takes whole steps only; NVDA's own pitch setting does the same. Volume changes at every
  number. All three run from 0 to 100 because a screen reader is told a slider's place as a percentage of its range:
  when Rate and Volume ran from -10 to +10, NVDA heard each step as 5.
- **Test**: type a text and press Play to hear it with the selected language's voice and adjustments. With "Test all
  languages together, as WorldVoice reads them" ticked, Play reads it the way WorldVoice does, each language with its
  own voice. The test speaks through the installed WorldVoice voice, so it sounds exactly as in use.

### Numbers and punctuation tab

The add-on's settings of the same names (see [Numbers and punctuation](#numbers-and-punctuation)). Beside each slider
is what it gives.

- **Number mode**: Off, Value (the default) or Number (digit by digit).
- **Group size**: in every mode, the digits in each piece of a number, from 0 up; 0 (the default) leaves numbers whole.
- **Number wait factor**: from 0 to 1000 ms, moving by 10 ms (0, the default, user request): the pause between numbers, and with a group size
  between a number's pieces and around a number.
- **Enable punctuation pause control**: ticked by default. Untick it for no pauses at punctuation and no marks left
  out.
- **Remove configured punctuation at pause points**: off by default. Unavailable while the pause control is off.
- **Punctuation wait factor**: from 0 to 1000 ms, moving by 10 ms (0, the default): the pause at punctuation. Unavailable while the pause
  control is off.
- **Punctuation pause characters**: the characters to pause at (and to remove), as typed, a space too; none by
  default. Unavailable while the pause control is off.

### Log tab

The debug log: see [The debug log](#the-debug-log).

### Reset all to default

On every tab. It asks first, then clears every WorldVoice setting: every voice choice, adjustment, language, number
and punctuation setting, and it turns the debug log off.

The configuration program lists the voices registered for 64-bit programs. A 32-bit program uses the 32-bit
registration of the same voices; a voice that is missing there, or cannot be loaded, is replaced by the main
language's voice.

## How it sounds

- **One format.** WorldVoice gives the program one format, 16-bit mono at the highest rate of the voices chosen in it
  (with none chosen, the rate of the voice that reads everything), settled when the program loads WorldVoice:
  programs open their sound player once, when they load the voice, so the format cannot change with the voice
  reading. A voice chosen later with a higher rate, or a voice's own rate changed, takes effect when the program loads
  WorldVoice again (in NVDA, choose another synthesizer and then SAPI 5 again, or restart NVDA), as a voice's own rate
  setting does. No voice is ever converted down, so nothing is lost, and a voice at that rate reaches the program
  exactly as it would on its own. The others are converted up with WorldVoice's own filter (`sapi\Resampler.h`), which
  adds nothing audible: what it leaves is at least 97 dB down, the limit of 16-bit sound (Windows' own converter
  leaves mirror images of the sound only 16 to 39 dB down). Until 31 October 2026 the format was always 44100 Hz: in
  NVDA, which cuts its player off in the middle of a sound at every interrupt, that cut clicked in Eloquence's 11025
  Hz sound made 44100 Hz, where Eloquence on its own did not (user report). If no voice can be loaded, WorldVoice gives
  44100 Hz.
- **Natural pauses.** Voices begin and end what they say with silence, as if each piece were a whole text. So that
  switching languages does not pause, the silence at the start of a piece is cut to 20 ms, and at its end, when another
  piece follows, to a natural pause: 250 ms after the end of a sentence, 150 ms after a comma, colon or semicolon, 80
  ms otherwise, with any silence asked for there (by the program, or a pause at punctuation) on top. Silence inside a
  piece is kept.
- **Voices ready before they are needed.** Every chosen voice is loaded when the program loads WorldVoice. A voice
  chosen after that starts loading with the next thing the program says, usually the name of the voice just chosen,
  so that the first text in its language does not wait for it (user request): a Vocalizer voice of 14 MB not read
  lately took some 700 ms. A voice that loads inside the program rather than in a helper of its own holds that one
  speech up while it loads (Cerence's and Eloquence's took up to half a second the first time, under 100 ms after
  that). A voice no longer chosen is let go, with its memory and any helpers, so going through the list of voices
  does not leave them all loaded.
- **The right language for each piece.** Each piece goes to its voice marked with its language (the voice's own locale
  of it, such as English (United Kingdom) for a British voice), so a voice that speaks several languages reads each
  piece in the right one.
- **Following the text.** Word positions and bookmarks refer to the program's own text, so following the text as it is
  read works as with any voice. Interrupting reaches the voice reading at once.
- **No old speech after an interrupt in NVDA.** NVDA's SAPI 5 driver (2026.3) can let a bit of an interrupted speech
  through, heard as a click when arrow keys interrupt quickly, with any SAPI 5 voice (user report). It keeps the start
  of each speech back until it has 50 ms, and its cancel does not empty that, so a speech interrupted before then
  began the next one; and it takes sound again before the voice has been told to stop. So WorldVoice gives the
  program the first 60 ms of a speech in one piece (it plays that at once), the rest in pieces of 10 ms, and nothing
  once the speech is stopped; when the program takes none of a piece, as NVDA does while it cancels, nothing more goes
  until the stop comes (half a second at most). The sound itself is the same as before, byte for byte.

## Where the settings are kept

In `HKEY_CURRENT_USER\SOFTWARE\WorldVoice`:

- `MainLanguage`, `LatinLanguage`, `HanLanguage`, `ArabicLanguage`, `CyrillicLanguage`, `DevanagariLanguage`,
  `BengaliLanguage`, `EthiopicLanguage`, `HebrewLanguage`, `TibetanLanguage`, `TifinaghLanguage`: language codes such
  as `en`, `zh`, `ja` (defaults: `en`, `en`, `zh`, `ar`, `ru`, `hi`, `bn`, `am`, `he`, `bo`, `zgh`).
- `NumberLanguage`: `main` (follow the main language, the default), `default` (follow the surrounding text; the name
  is the add-on's, whose default it is), or a language code such as `en`.
- `Voices\<language>`: the voice chosen for the language, as its SAPI 5 token, such as
  `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Voices\Tokens\TTS_MS_EN-US_ZIRA_11.0`; no value means None.
- `Adjustments\<language>`: DWORDs `RatePercent`, `PitchPercent` and `VolumePercent`, 0 to 100, 50 as the speaking
  program asks. A `Rate` or `Volume` (-10 to 10) or `Pitch` (-25 to 25) saved by an older version, in whole steps, is
  still read, and replaced at the next save.
- `NumberMode`: `none`, `value` (the default) or `number`; any other value reads as `value`.
- `NumberGroupSize`: DWORD, 0 to 2147483647 (default 0); any other value reads as 0.
- `NumberWaitFactor`: DWORD, the pause in ms, 0 to 1000 (default 0).
- `PunctuationWaitFactor`: DWORD, the pause in ms, 0 to 1000 (default 0).
- `PunctuationPause`, `RemovePunctuation`: DWORDs, 1 when "Enable punctuation pause control" (the default) or "Remove
  configured punctuation at pause points" is ticked.
- `PunctuationCharacters`: the punctuation pause characters, as typed; no value means none.
- `PairWaitFactor` and `GlobalWaitFactor`, from earlier versions, are no longer read.
- `Log`: DWORD, 1 while the debug log is on.

## The debug log

For finding out what the voice does: how WorldVoice split each text by language, which voice read each piece, how
much audio it gave and how long it all took, and any voice that could not be loaded. It is off unless you turn it on.

**Turning it on and off.** On the configuration program's Log tab: "Write a debug log". It takes effect within a
second, also in programs already using the voice. The tab also shows where the log is and how big; "Open the log
folder" opens it in File Explorer with the log selected, to copy or send it, and "Clear the log..." deletes it, after
asking. The switch is the DWORD value `Log` (1 on, 0 off) in `HKEY_CURRENT_USER\SOFTWARE\WorldVoice`. Without the
configuration program, in a Command Prompt or the Windows+R box:

```bat
reg add "HKCU\SOFTWARE\WorldVoice" /v Log /t REG_DWORD /d 1 /f
reg add "HKCU\SOFTWARE\WorldVoice" /v Log /t REG_DWORD /d 0 /f
```

**Where it is.** `%TEMP%\WorldVoice.log`, usually `C:\Users\<your name>\AppData\Local\Temp\WorldVoice.log`. Each line
starts with the time. The voice adds to the file and never empties it, so clear it when you no longer need it.

The log holds all the text the voice read. Turn it off when you have finished, and look through it before you share
it.

## What the setup installs

Everything goes to `C:\Program Files\WorldVoice`:

- `x64\WorldVoiceSapi.dll` and `x86\WorldVoiceSapi.dll`: the voice, for 64-bit and 32-bit programs
- `WorldVoiceConfig.exe`: the configuration program
- `README.txt`: the user's guide (`setup\README.txt` here)
- `LICENSE.txt`: the GNU General Public License version 2

The voice is registered for 64-bit and 32-bit programs as "WorldVoice"
(`HKLM\SOFTWARE\Microsoft\Speech\Voices\Tokens\WorldVoice`; class `{47BE0B8C-0DF1-4FB0-BBE9-5EA76A365C4C}`). The setup
offers a Start Menu shortcut and a desktop shortcut to the configuration program, and on its last page offers to open
the README, unticked.

## Building

### What it needs

- Windows 10 or 11, 64-bit.
- [Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/) (2022 or later) with "Desktop development
  with C++".
- [Inno Setup 7](https://jrsoftware.org/isdl.php), in its default folder (`C:\Program Files\Inno Setup 7`, or
  `C:\Program Files (x86)\Inno Setup 7`), for the setup. Without it, `build.cmd` still builds the voice and the
  configuration program, and says that the setup was not made.
- [Python 3](https://www.python.org/downloads/), only to make `common\ScriptData.h` again (see
  [The script table](#the-script-table)).

### Build

From the project folder, in a Command Prompt:

```bat
build.cmd
```

This builds `build\x64\WorldVoiceSapi.dll`, `build\x86\WorldVoiceSapi.dll` and `build\WorldVoiceConfig.exe`, then the
setup, `Output\WorldVoice for SAPI 5 Setup.exe` (under a minute). To clean the folder afterwards, delete `build\` and
`Output\`.

### The script table

Only needed when the WorldVoice add-on's language detection changes; `common\ScriptData.h` in this repository was made
from the add-on's version 7.0, with Python 3.13 (the Python NVDA 2026.3 runs the add-on on).

```bat
python tools\make_scripts.py "<WorldVoice add-on>\synthDrivers\WorldVoice"
```

This writes `common\ScriptData.h`: the Unicode script of every character (from the add-on's
`unicodeScripts\script_data.py`, Unicode 18.0.0), the languages each script can be and the scripts with a language
setting (from its `languageDetection\scriptLanguages.py`), and what the add-on asks Python about characters: digits
(`str.isdecimal()`, `\d`), spaces (`str.isspace()`), word characters (`\w`) and the Latin-1 punctuation and symbols
a number may hold. Run it with the Python NVDA runs the add-on on, so these answers are the add-on's.
The table is made from the add-on rather than taken from Windows, whose Unicode data is older, so that WorldVoice
splits a text exactly as the add-on does. Only the languages each script can be are added to as the voice runs: the
languages of the voices chosen that Windows says are written in a script, after the add-on's (see
[How WorldVoice splits a text](#how-worldvoice-splits-a-text)).

## What is in this repository

- `build.cmd`: builds the voice and the configuration program into `build\`, then the setup into `Output\`.
- `common\WorldVoice.h`: the settings, the installed voices, and the language detection (shared by both).
- `common\ScriptData.h`: the script table (generated, see [The script table](#the-script-table)).
- `sapi\WorldVoiceSapi.cpp`: the voice, which splits the text and drives each language's voice.
- `sapi\Pipeline.h`: the add-on's number mode and pauses at punctuation.
- `sapi\Resampler.h`: the filter that converts each voice's sound to WorldVoice's rate.
- `sapi\WorldVoiceSapi.rc` and `.def`: the voice's version information and exports.
- `config\`: the configuration program (`WorldVoiceConfig.cpp`, `.rc`, `resource.h`, `.manifest`).
- `setup\worldvoice.iss`: the setup (Inno Setup).
- `setup\README.txt`: the user's guide the setup installs.
- `tools\make_scripts.py`: makes `common\ScriptData.h`.
- `LICENSE`: the GNU General Public License version 2.
- `workflow.md` and `CLAUDE.md`: the conventions for working on this project.

Made while building: `build\` and `Output\` (the setup); `.gitignore` leaves them out.

## Where it comes from

The language detection is a rule-for-rule port of the WorldVoice NVDA add-on's (version 7.0, its `languageDetection`
module: `find_language_for_script`, `_language_for_character`, `add_detected_language_commands` and
`process_for_spelling`, with the number language of `detect_with_number_language`, and version 7.1's rule for the
digits of a script), and `common\ScriptData.h` is generated from that add-on's code. The number mode and the pauses
at punctuation are a rule-for-rule port of version 7.0's speech pipeline (`remove_thousands_separators`,
`inject_numbers`, `inject_punctuation_pause` and `number_wait_factor`). WorldVoice is by Tseng Woody: <https://github.com/tsengwoody/WorldVoice>. This
voice also has the add-on's name. The rest (the SAPI 5 voice, the sound conversion and the configuration program) is
written for this voice.

## Licence

WorldVoice for SAPI 5 is free software: you can redistribute it and/or modify it under the terms of the GNU General
Public License version 2, as published by the Free Software Foundation. It is distributed in the hope that it will be
useful, but without any warranty; without even the implied warranty of merchantability or fitness for a particular
purpose. See [LICENSE](LICENSE) for the full text.

- WorldVoice for SAPI 5's own code: copyright Loh Boon Keat.
- The language detection's rules, the number mode, the pauses at punctuation and `common\ScriptData.h` come from the
  [WorldVoice add-on](https://github.com/tsengwoody/WorldVoice) by Tseng Woody, which is under the GNU General Public
  License.
- The script table's Unicode data: Unicode, Inc.'s character database (Unicode 18.0.0), as the add-on has it.

## Credits

- Tseng Woody, for the [WorldVoice NVDA add-on](https://github.com/tsengwoody/WorldVoice), whose language detection,
  number mode and pauses at punctuation this follows rule for rule.
- Claude Opus 5.5 (Anthropic), at ultracode effort, which wrote all of WorldVoice for SAPI 5 by vibe coding with Loh
  Boon Keat.
