# Spelling

Misspelled words get a red squiggle. Right-click one for suggestions or **Add to
dictionary**.

![A misspelled word with suggestions](images/spelling.png)

The **Spelling** menu switches checking on or off and picks the language.

## Supported

Prose files: plain text, Markdown, rich text and `.rst`. Words you add are saved
in `~/config/settings/Inkwell_dictionary`. English (US) comes with Inkwell.

## More languages

Dictionaries are Hunspell pairs (`xx_YY.aff` and `xx_YY.dic`). Copy both to
`~/config/non-packaged/data/Inkwell/dictionaries/` and restart Inkwell.

## Not supported

Source code is not checked. Capitals-only and MixedCase words, numbers, web
addresses and Markdown code are skipped. Word compounding is not supported, so
languages that rely on it, such as German or Finnish, will flag valid words.
