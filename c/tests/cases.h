/* The reference cases of the Rust tests (tests/ of the crate) as plain C tables, shared by the C and C++ tests of c/ffi and c/native.
 * In the texts {…} is a meta TAG sequence, expanded by expand_tags: {<font ja} {</font} {:color red}, and
 * the emoji tags {gbsct} of 🏴. */
#ifndef UNISCRIPT_CASES_H
#define UNISCRIPT_CASES_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* the tables leave out trailing fields (html_case.message) */
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"

#define HEADER "<:uniscript version=\"https://uniscript.org/v1\">"
#define SCOTLAND "🏴{gbsct}"
#define COUNT(table) (sizeof(table) / sizeof(table[0]))

enum { TAG_BASE = 0xE0000, CANCEL_TAG = 0xE007F, TAG_OPEN = '{', TAG_CLOSE = '}' };

/* The text with each {spelled} replaced by TAG characters (U+E0000 + ASCII, 4 UTF-8 bytes) and CANCEL TAG; malloc'ed */
static char *expand_tags(const char *text) {
	char *out = (char *)malloc(strlen(text) * 4 + 5), *write = out;
	int inside = 0;
	for (const char *read = text; *read; read++) {
		unsigned code = (unsigned char)*read;
		if (code == TAG_OPEN || code == TAG_CLOSE) {
			inside = code == TAG_OPEN;
			if (inside) continue;
			code = CANCEL_TAG;
		} else if (!inside) {
			*write++ = *read;
			continue;
		} else {
			code += TAG_BASE;
		}
		*write++ = (char)(0xF0 | (code >> 18));
		*write++ = (char)(0x80 | ((code >> 12) & 0x3F));
		*write++ = (char)(0x80 | ((code >> 6) & 0x3F));
		*write++ = (char)(0x80 | (code & 0x3F));
	}
	*write = 0;
	return out;
}

typedef struct { const char *uniscript, *unicode; } conversion_case;
/* a single warning: the text in UNISCRIPT_WARN, the error UNISCRIPT_UNSUPPORTED in UNISCRIPT_ERROR */
typedef struct { const char *uniscript, *unicode, *message; size_t at; } warning_case;
typedef struct { const char *uniscript; int kind; const char *detail, *error; } error_case;
typedef struct { const char *uniscript, *unicode, *messages[3]; } lenient_case;
/* invalid UTF-8 in UNISCRIPT_LENIENT: U+FFFD for each maximal invalid subpart, warnings at offsets of the input; the
 * conversion's own warnings follow, at offsets of the repaired text */
typedef struct { const char *source, *unicode; struct { const char *message; size_t at; } warnings[4]; } repair_case;
typedef struct { const char *source; int found; const char *version; size_t length; } header_case;
/* uniscript_html of the tagged text: exactly the html, or containing it; at most one warning */
typedef struct { const char *tagged, *html; int contains; const char *message; size_t at; } html_case;
typedef struct { const char *name, *lang, *first_family, *first_feature; } font_case;

/* uniscript → Unicode without warnings, and back to the same uniscript */
static const conversion_case round_trips[] = {
	{"\\<:mars/> x", "\\♂ x"}, {"\\<:e-with-acute/>", "\\é"}, {"\\\\<::>x \\<::>x", "\\\\:x \\:x"}, /* no \: after a backslash */
	{"<:i>", "ⅈ"}, {"<:i>x \\:alpha<:i>", "ⅈx αⅈ"},
	{"\\:bold-Alpha", "𝚨"}, {"\\:bold-alpha", "𝛂"}, {"<:bold-italic Alpha/>", "𝜜"}, {"<:bold-italic alpha/>", "𝜶"},
	{"<:sans-bold Alpha/>", "𝝖"}, {"<:sans-bold alpha/>", "𝝰"}, {"<:sans-bold-italic Alpha/>", "𝞐"},
	{"<:sans-bold-italic alpha/>", "𝞪"}, {"\\:double-gamma", "ℽ"},
	{"<:bold-script B/>", "𝓑"}, {"\\:bold-A", "𝐀"}, {"\\:upper-minus", "⁻"},
	{"x <:font cuneiform-hittite>\\:cuneiform-sign-an<:/font> y", "x {<font cuneiform-hittite}𒀭{</font} y"},
	{"<:color #ff8800>ab<:/color>", "{<color #ff8800}ab{</color}"},
	{"<:color #ff8800 A/>", "A{:color #ff8800}"},
	{"<:color #ff8800 mirror red A/>", "A\U000E0072\U000E004D{:color #ff8800}"},
	{"<:color #ff8800 angle 90 alpha/>", "α{:color #ff8800}{:angle 90}"},
	{"<:color red B/>", "B{:color red}"}, /* the r of "color red" is no red suffix control */
	{"<:red-haired woman/>", "👩\u200D🦰"}, {"<:dark-skinned woman/>", "👩🏿"},
	/* Unicode names without their filler word (letter, sign …), not stored but read with one put back */
	{"\\:syriac-taw", "ܬ"}, {"\\:phaistos-bee", "𐇱"},
};

/* uniscript → Unicode without warnings */
static const conversion_case converts[] = {
	{"\\\\:mars x \\:mars", "\\:mars x ♂"}, {"\\\\U1F60D \\U1F60D", "\\U1F60D 😍"}, {"a\\\\\\:b", "a\\\\:b"}, /* a backslash escapes the short marker */
	{"\\:i <:i/> <:<> <:a>", "ⅈ ⅈ < a"},
	{"<:bold ϑ/>", "𝛝"}, {"<:italic ω/>", "𝜔"},
	{"<:bold italic alpha/>", "𝜶"}, {"<:italic bold A/>", "𝑨"}, {"<:sans bold italic alpha/>", "𝞪"}, /* stacked styles */
	{"<:bold sans italic Alpha/>", "𝞐"}, {"<:bold fracture A/>", "𝕬"}, {"<:fraktur bold A/>", "𝕬"},
	{"<:bold script B/>", "𝓑"}, {"<:mirror bold italic A/>", "𝑨\U000E004D"},
	{"<:greek bold a/>", "𝛂"}, {"<:bold greek a/>", "𝛂"}, {"<:greek bold alpha/>", "𝛂"},
	{"\\:alpha", "α"}, {"\\:infinity", "∞"}, {"\\:greek-small-letter-alpha", "α"}, {"\\:dopf", "𝕕"},
	{"\\:LATIN-CAPITAL-LETTER-ETH", "Ð"}, {"\\:GREEK-SMALL-LETTER-ALPHA", "α"},
	{"\\:alpha > \\:beta", "α > β"}, {"\\:forall x \\:in \\:double-R", "∀ x ∈ ℝ"},
	{"\\:fracture-A", "𝔄"}, {"\\:fracture-A-b-c-", "𝔄𝔟𝔠"}, {"<:fracture> A b c <:>", "𝔄 𝔟 𝔠"},
	{"<:greek> a b g d <:/greek>", "α β γ δ"}, {"\\:double-d", "𝕕"}, {"\\:double-d", "𝕕"}, {"x\\:upper-a", "xᵃ"},
	{"\\:ligature-ae", "æ"}, {"\\:reverseInPlace-e", "ɘ"}, {"<:iconic ⚠/>", "⚠\uFE0F"},
	{"<:greek> athos <:/greek>", "αθος"}, {"\\:greek-th-ch-ps", "θχψ"}, {"\\:greek-eta-Omega-lambda", "ηΩλ"},
	{"\\:greek-a", "α"},
	{"<:greek> filosofia kosmos<:/greek>", "φιλοσοφια κοσμος"}, {"\\:greek-a-kosmos", "ακοσμος"}, /* spaces next to a word stay */
	{"\\:greek-phi-chi", "φχ"}, {"<:greek>\nkosmos\t<:/greek>", "κοσμος"}, {"<:greek>  athos  <:/greek>", " αθος "},
	{"<:greek>\r\nkosmos\r\n<:/greek>", "κοσμος"}, {"<:greek>\nfilosofia\nkosmos\n<:/greek>", "φιλοσοφια\nκοσμος"},
	{"\\:red-circle", "🔴"}, {"\\:brown-heart", "🤎"}, {"\\:red-A", "A\U000E0072"}, {"\\:mirror-e", "e\U000E004D"},
	{"<:mirror 𓀀/>", "𓀀\U00013440"},
	{"\\:mirror-red-A", "A\U000E0072\U000E004D"}, {"\\:red-mirror-A", "A\U000E004D\U000E0072"},
	{"\\:reverse-red-R", "R\U000E0072\U000E004D"},
	{"\\:mirror-red-A-b", "A\U000E0072\U000E004Db\U000E0072\U000E004D"}, {"\\:mirror-red-circle", "🔴\U000E004D"},
	{"<:above 𓀀 𓁐/>", "𓀀\U00013430𓁐"}, {"<:beside 犭 句/>", "⿰犭句"},
	{"\\:egyptian-A1", "𓀀"}, {"\\:gardiner-A1", "𓀀"}, {"\\:hieroglyph-A1", "𓀀"}, {"\\:egyptian-seated-man", "𓀀"},
	{"\\:egyptian-man-sitting", "𓀀"}, {"<:egyptian man-sitting/>", "𓀀"},
	{"\\:egyptian-a2", "𓀁"}, {"\\:egyptian-seated-man", "𓀀"}, {"\\:fracture-A", "𝔄"},
	{"\\:mirror-red-A", "A\U000E0072\U000E004D"}, {"\\:anatolian-caput", "\U00014409"},
	{"<:egyptian> A1 Aa1 <:/egyptian>", "𓀀 𓐍"}, {"\\:mirror-egyptian-A1", "𓀀\U00013440"},
	{"\\:egyptian-red-crown", "𓋔"}, {"\\:egyptian-A1-red-crown", "𓀀𓋔"}, {"\\:egyptian-red-crown-A1", "𓋔𓀀"},
	{"\\:egyptian-above-A1-A2", "𓀀\U00013430𓀁"}, {"\\:above-egyptian-A1-A2", "𓀀\U00013430𓀁"},
	{"\\:egyptian-beside-sun-red-crown", "𓇳\U00013431𓋔"}, {"<:egyptian above 𓀀 A2/>", "𓀀\U00013430𓀁"},
	{"<:above 宀 beside 电 电/>", "⿱宀⿰电电"}, {"<:beside 电 above 电 电/>", "⿰电⿱电电"},
	{"<:above 宀 beside 女 above 子 子/>", "⿱宀⿰女⿱子子"},
	{"\\:egyptian-above-A1-beside-A2-A3", "𓀀\U00013430\U00013437𓀁\U00013431𓀂\U00013438"},
	{"\\:anatolian-1", "\U00014400"}, {"\\:luwian-10A", "\U0001440A"}, {"\\:hieroglyph-1", "\U00014400"},
	{"\\:anatolian-CAPUT", "\U00014409"}, {"\\:anatolian-ta2", "\U0001441E"}, {"\\:hieroglyph-SCRIBA", "\U0001456D"},
	{"\\:gr-a", "α"}, {"\\:eg-A1", "𓀀"}, {"\\:cn-kou", "口"}, {"\\:cn-kou4", "扣"},
	{"<:chinese> wo3 ai4 ni3 <:/chinese>", "我 爱 你"},
	{"\\:cn-yi2", "疑"}, {"<:cn yi2.2/>", "移"}, {"<:cn biang2.2/>", "𰻞"},
	{"\\:cuneiform-a2", "𒀉"}, {"\\:cu-sha3", "𒊮"}, {"\\:sumerian-dingir", "𒀭"},
	{"<:<> <::> <<::>", "< : <:"}, {"\\:less:", "<:"},
	/* a *readings block splits an unknown word into whole readings; greek still spells letters */
	{"<:chinese> shihan <:/chinese>", "是汉"}, {"<:chinese> woaini <:/chinese>", "我爱你"},
	{"<:chinese> shi han nuli <:/chinese>", "是 汉 努里"}, {"<:chinese> nu3li4 <:/chinese>", "努力"},
	{"<:chinese shihan/>", "是汉"}, {"<:greek> metal <:/greek>", "μεταλ"},
	{HEADER "\n\\:alpha\n", "α\n"}, {HEADER " \\:alpha", " α"}, {"<:uniscript>\\:alpha", "α"},
	{"<<::>uniscript version=\"https://uniscript.org/v1\">", HEADER}, /* the escaped header is text */
	{"<:lang ja><:font han-jis78>直", "{<lang ja}{<font han-jis78}直"},
	{"<:color #ff8800 A b/>", "A{:color #ff8800}b{:color #ff8800}"},
	{"<:color #ff8800 e\u0301/>", "e\u0301{:color #ff8800}"},
	{"\\:angle", "∠"}, {"<:angle with s inside/>", "⦞"}, {"<:angle 90 A/>", "A{:angle 90}"}, /* entity names win */
	{SCOTLAND, SCOTLAND},
	/* code points: prefixed U+ U 0x (1–8 digits), bare (4–8), \U without the colon; names win */
	{"\\:1F60D", "😍"}, {"\\:U1F60D", "😍"}, {"\\:0x1F60D", "😍"}, {"\\U1F60D", "😍"}, {"\\:U+1F60D", "😍"},
	{"\\:u+1f60d", "😍"}, {"<:U+1F60D/>", "😍"}, {"<:0x1F60D/>", "😍"}, {"<:1F60D/>", "😍"}, {"<:u1f60d/>", "😍"},
	{"\\U0001F60D", "😍"}, {"\\:U+41 \\:0x42 <:u+43/>", "A B C"}, {"\\:1F60D. <:1F60D/>x (\\U1F60D)", "😍. 😍x (😍)"},
	{"<:greek> a \\:03B2 <:/greek>", "α β"}, {"\\:bed \\:BbbA \\:U+BBBA", "🛏 𝔸 뮺"},
	{"C:\\Users\\U1F60Dx \\UABC \\u00e9", "C:\\Users\\U1F60Dx \\UABC \\u00e9"}, {"\\<:U>1F60D", "\\U1F60D"},
	{"<:dark-skinned red-haired woman/>", "👩🏿\u200D🦰"}, {"\\:woman\\:red-hair", "👩\u200D🦰"},
	/* explicit forms of inline tags convert without the opener warning */
	{"<:alpha/>", "α"}, {"<:greek athos/>", "αθος"}, {"\\:greek-athos", "αθος"}, {"<:fracture A b c/>", "𝔄𝔟𝔠"},
	{"<:font han-japanese>直<:/font>", "{<font han-japanese}直{</font}"}, {HEADER "\nA", "A"},
	/* algorithmic Unicode names (UAX #44 NR1, NR2), derived from the code point, not in the index */
	{"<:CJK UNIFIED IDEOGRAPH-4E00/>", "一"}, {"<:cjk unified ideograph-31cb0/>", "𱲰"},
	{"<:CJK COMPATIBILITY IDEOGRAPH-F900/>", "\uF900"}, {"<:TANGUT COMPONENT-001/>", "𘠀"},
	{"<:egyptian hieroglyph-13460/>", "𓑠"}, {"<:HANGUL SYLLABLE GA/>", "가"}, {"<:hangul syllable hih/>", "힣"},
	{"<:HANGUL SYLLABLE SWAELP/>", "쇒"}, {"\\:cjk-unified-ideograph-4e00", "一"},
	/* a block operand is a code point only with the prefix U+ or 0x: beef stays a word */
	{"<:bold 0x41/>", "𝐀"}, {"<:bold U+41 U+42/>", "𝐀𝐁"}, {"<:fracture u+61/>", "𝔞"}, {"<:red U+2661/>", "♡\U000E0072"},
	{"<:greek beef/>", "βεεφ"},
	/* final sigma: after a letter and before none; a lone s stays σ, sigma always σ, c types ς */
	{"<:greek> s kosmoc <:/greek>", "σ κοσμος"}, {"<:greek kosmo sigma/>", "κοσμοσ"}, {"<:greek> psis kosmos <:/greek>", "ψις κοσμος"},
	/* the whole name, then by its ending: the shortest name ending so, on a tie the lowest code point (syriac before hatran) */
	{"\\:phaistos-disc-sign-bee <:SYRIAC TAW/> \\:letter-taw \\:taw", "𐇱 ܬ ܬ ܬ"},
};

/* Unicode → uniscript in ASCII only, and back */
static const conversion_case ascii_spells[] = {
	{"\\<:U+E000/> \\<:e-with-acute/>", "\\\uE000 \\é"},
	{"\\:alpha \\:U+E000 <:U+E000/>x", "α \uE000 \uE000x"}, {"<:red U+E000/>", "\uE000\U000E0072"},
	{"\\:e-with-acute \\:grinning-face", "é 😀"}, {"\\:U+10FFFD.", "\U0010FFFD."},
};

/* Unicode → uniscript */
static const conversion_case spells_back[] = {
	{"\\:mirror-red-A \\:mirror-red-circle", "A\U000E0072\U000E004D 🔴\U000E004D"},
	{"\\:egyptian-A1 \\:egyptian-Aa1", "𓀀 𓐍"},
	{"\\:alpha \\:Omega \\:fracture-A \\:infinity \\:double-R", "α Ω 𝔄 ∞ ℝ"},
	{"\\:red-A \\:red-circle x\\:upper-a", "A\U000E0072 🔴 xᵃ"},
	{"a <<::> b \\<::> c", "a <: b \\: c"},
	{"<:dark-skinned woman/>\\:red-hair", "👩🏿\u200D🦰"},
	{"print(\"\\<:U>0001F60D\") \\Users", "print(\"\\U0001F60D\") \\Users"}, /* a literal \U code point is escaped */
};

/* uniscript_explicit: the inline tags, which warn, in their explicit form; everything else stays */
typedef struct { const char *source, *rewritten; } explicit_case;
static const explicit_case explicits[] = {
	{"\\<:mars> \\\\:mars", "\\<:mars/> \\\\:mars"},
	{HEADER "\n<:alpha> <:greek> athos <:/greek> <:alpha>x <:color #ff8800 A> <:font han-japanese>直<:/font> <<::>alpha>",
	 HEADER "\n\\:alpha <:greek> athos <:/greek> <:alpha/>x <:color #ff8800 A/> <:font han-japanese>直<:/font> <<::>alpha>"},
	{"<:greek athos> <:red-haired woman> <:color red A> <:fracture 7>", "\\:greek-athos <:red-haired woman/> <:color red A/> \\:fracture-7"},
	{"\\:alpha <:alpha/> <:/greek> <:>", "\\:alpha <:alpha/> <:/greek> <:>"},
};

/* Unicode → uniscript → the same Unicode */
static const char *const restores[] = {
	"\\♂ x", "\\é", "\\\\:x \\:x",
	"∀x∈ℝ: 𝔄 A\U000E0072\U000E004D 𓀀\U00013440 ⿰犭句 <: é 🔴 日本語",
	SCOTLAND,
	"a{:blink fast}", /* a key the entities do not know: spelled out */
	"print(\"\\U0001F60D\")",
};

static const warning_case warns[] = {
	{"<:greek q>", "q", "no greek form of q", 0},
	{"x <:fracture 7>", "x 7", "no fracture form of 7", 2},
	{"<:left 𓀀>", "𓀀", "left does not apply to 𓀀", 0},
	/* a color the fonts cannot show falls back to its color meta, after the suffix controls */
	{"<:red 𓀀>", "𓀀{:color red}", "red on 𓀀 kept as color meta", 0},
	{"<:mirror red 狗>", "狗\U000E004D{:color red}", "red on 狗 kept as color meta", 0},
	{"<:beside a b>", "ab", "no beside group of a", 0},
	{"<:double bold A>", "𝐀", "no double form of 𝐀", 0}, /* a style without a combination keeps the inner style */
	{"<:uniscript version=\"https://example.com/v1\">A", "A", "unsupported uniscript version https://example.com/v1", 0}, /* no uniscript.org/vN */
	{"<:font Santakku>", "{<font Santakku}", "Santakku is no font style of the entities, used as a font family", 0},
	/* invalid code points stay as written */
	{"\\:D800", "\\:D800", "invalid code point U+D800", 0},
	{"x <:U+110000>", "x <:U+110000>", "invalid code point U+110000", 2},
	{"\\UDFFF", "\\UDFFF", "invalid code point U+DFFF", 0},
	/* an inline tag reads as an opening tag: it warns with its explicit forms */
	{"<:alpha>", "α", "<:alpha> looks like an opening tag: write \\:alpha or <:alpha/>", 0},
	{"<:greek athos>", "αθος", "<:greek athos> looks like an opening tag: write \\:greek-athos, <:greek> athos <:/greek> or <:greek athos/>", 0},
	{"<:color #ff8800 A>", "A{:color #ff8800}", "<:color #ff8800 A> looks like an opening tag: write <:color #ff8800 A/>", 0},
	{"<:alpha>x", "αx", "<:alpha> looks like an opening tag: write <:alpha/>", 0},
	{"<:fracture A b c>", "𝔄𝔟𝔠", "<:fracture A b c> looks like an opening tag: write \\:fracture-A-b-c or <:fracture A b c/>", 0},
	{"<:red-haired woman>", "👩\u200D🦰", "<:red-haired woman> looks like an opening tag: write <:red-haired> woman <:/red-haired> or <:red-haired woman/>", 0},
	{"x <:U+03B1>", "x α", "<:U+03B1> looks like an opening tag: write <:U+03B1/>", 2},
	{"<:chinese> abcde <:/chinese>", "abcde", "no chinese form of abcde", 11},
	{"<:chinese> shi qqq <:/chinese>", "是 qqq", "no chinese form of qqq", 11},
	/* a Unicode prefix stacked on a hex one is read, with a warning naming the plain forms */
	{"\\:u+0x1bd6d", "𛵭", "u+0x1bd6d has two prefixes: write \\:0x1bd6d or \\:U+1BD6D", 0},
};

/* errors in UNISCRIPT_WARN */
static const error_case errors[] = {
	{"<:nosuchthing> x", 1 /* UNISCRIPT_UNKNOWN_ENTITY */, "nosuchthing", "unknown uniscript entity: nosuchthing"},
	{"a <: b", 2 /* UNISCRIPT_UNCLOSED */, "<: b", "unclosed <: at <: b"},
	{"x " HEADER, 1, "uniscript version=\"https://uniscript.org/v1\"", "unknown uniscript entity: uniscript version=\"https://uniscript.org/v1\""},
	{"<:color red;x A>", 4 /* UNISCRIPT_INVALID_META */, "color red;x A", "invalid meta value in <:color red;x A>"},
	{"\\:1F60Dx", 1, "1F60Dx", "unknown uniscript entity: 1F60Dx"}, /* a code point ends where a name ends */
	{"\\:ab", 1, "ab", "unknown uniscript entity: ab"}, /* bare hex needs 4 digits */
	{"<:CJK UNIFIED IDEOGRAPH-0041/>", 1, "CJK UNIFIED IDEOGRAPH-0041", "unknown uniscript entity: CJK UNIFIED IDEOGRAPH-0041"},
	{"<:HANGUL SYLLABLE XYZ/>", 1, "HANGUL SYLLABLE XYZ", "unknown uniscript entity: HANGUL SYLLABLE XYZ"},
	{"<:TANGUT COMPONENT-000/>", 1, "TANGUT COMPONENT-000", "unknown uniscript entity: TANGUT COMPONENT-000"},
};

static const lenient_case lenients[] = {
	{"\\:alpha <:nosuchthing> \\:nosuch \\:beta", "α <:nosuchthing> \\:nosuch β",
	 {"unknown uniscript entity: nosuchthing", "unknown uniscript entity: nosuch"}},
	{"<:color red;x A> \\:alpha", "<:color red;x A> α", {"invalid meta value in <:color red;x A>"}},
	{"\\:alpha a <: b", "α a <: b", {"unclosed <: at <: b"}},
	{"<:fracture 7>", "7", {"no fracture form of 7"}},
	{"<:uniscript version=\"https://uniscript.org/v2\">A", "A", {NULL}}, /* backwards compatible: any uniscript.org/vN */
};

static const repair_case repairs[] = {
	{"a\xFF" "b\\:alpha", "a\uFFFDbα", {{"invalid UTF-8 byte 0xFF replaced by U+FFFD", 1}}},
	{"\xE2\x82\\:beta", "\uFFFDβ", {{"invalid UTF-8 byte 0xE2 replaced by U+FFFD", 0}}}, /* truncated: one U+FFFD */
	{"\xC0\x80", "\uFFFD\uFFFD", {{"invalid UTF-8 byte 0xC0 replaced by U+FFFD", 0}, {"invalid UTF-8 byte 0x80 replaced by U+FFFD", 1}}},
	{"\xED\xA0\x80", "\uFFFD\uFFFD\uFFFD", /* a surrogate */
	 {{"invalid UTF-8 byte 0xED replaced by U+FFFD", 0}, {"invalid UTF-8 byte 0xA0 replaced by U+FFFD", 1},
	  {"invalid UTF-8 byte 0x80 replaced by U+FFFD", 2}}},
	{"\xFF<:fracture 7>", "\uFFFD" "7", {{"invalid UTF-8 byte 0xFF replaced by U+FFFD", 0}, {"no fracture form of 7", 3}}},
	{"\xFF<:nosuch>", "\uFFFD<:nosuch>", {{"invalid UTF-8 byte 0xFF replaced by U+FFFD", 0}, {"unknown uniscript entity: nosuch", 3}}},
};

static const header_case headers[] = {
	{HEADER, 1, "https://uniscript.org/v1", 47},
	{HEADER "\r\nx", 1, "https://uniscript.org/v1", 49},
	{"<:uniscript>", 1, "", 12},
	{"<:uniscripts>", 0, "", 0},
	{"x <:uniscript>", 0, "", 0},
};

static const html_case htmls[] = {
	{"a<b {<font cuneiform-hittite}𒀭A{:color #ff8800}{:angle 90}{</font}",
	 "a&lt;b <span lang=\"hit-Xsux\" style=\"font-family: 'UllikummiA', 'UllikummiB', 'UllikummiC', 'Noto Sans Cuneiform'\">𒀭"
	 "<span style=\"color: #ff8800\"><span style=\"display: inline-block; transform: rotate(90deg)\">A</span></span></span>", 0},
	{"e\U000E004D{:color blue}", "<span style=\"color: blue\">e\U000E004D</span>", 0}, /* suffix controls stay */
	{"{<lang ja}直", "<span lang=\"ja\">直</span>", 0},
	{"{<font Santakku}𒀭", "<span style=\"font-family: 'Santakku'\">𒀭</span>", 0},
	{"{<color red}a{<size 2em}b{</color}c{</size}", /* crossing spans are split to nest */
	 "<span style=\"color: red\">a<span style=\"font-size: 2em\">b</span></span><span style=\"font-size: 2em\">c</span>", 0},
	{"{<font han-jis78}辻", "style=\"font-family: 'Noto Sans CJK JP', 'Hiragino Sans'; font-feature-settings: 'jp78'\"", 1},
	{"a{:blink fast}", "<span data-blink=\"fast\">a</span>", 0, "unknown meta key blink", 1},
	{"{</font}", "", 0, "</font closes no open font", 0},
	{SCOTLAND, SCOTLAND, 0},
};

static const font_case fonts[] = {
	{"cuneiform-old-babylonian", "akk-Xsux-x-oldbab", "Santakku", NULL},
	{"han-japanese", "ja", NULL, NULL},
	{"han-jis78", "ja", "Noto Sans CJK JP", "jp78"},
	{"nosuchfont", NULL, NULL, NULL},
};

#endif
