//! LaTeX → Unicode: `\(\lambda(x:A).\ t(x)\)` → `λ(x:A). t(x)`; [`Uniscript::to_uniscript`] spells the result as
//! uniscript. Math delimiters and sizing commands go, a command naming an entity becomes its text (`\Pi` Π, `\to` →),
//! fonts and scripts take the block forms (`\mathbb{N}` ℕ, `x^{n+1}` xⁿ⁺¹), accents their combining marks (`\hat{x}` x̂),
//! `\frac{a}{b}` is a/b and `\sqrt{x}` √x. What has no Unicode counterpart stays as written, with a warning.
//! [`Uniscript::latex_to_uniscript`] keeps the LaTeX names: `\:lambda(x:A). t(x)`.

use crate::{self_closed_form, Uniscript, Warning};

const COMMAND_START: char = '\\';
const GROUP_OPEN: char = '{';
const GROUP_CLOSE: char = '}';
const MATH_SHIFT: char = '$';
/// `\(` `\)` `\[` `\]`: math needs no marking in Unicode
const MATH_DELIMITERS: [char; 4] = ['(', ')', '[', ']'];
/// `\ ` `\,` `\;` `\:` `\>`: spaces; `\!`, the negative space, is nothing
const SPACE_COMMANDS: [char; 5] = [' ', ',', ';', ':', '>'];
const NEGATIVE_SPACE: char = '!';
const LINE_BREAK: char = '\\';
/// `\{` `\%` …: the character itself
const ESCAPED_CHARACTERS: [char; 8] = ['{', '}', '$', '%', '&', '#', '_', '^'];
/// spaces after a command name end it: dropped after a letter (`\lambda x` is λx), kept after a symbol (`\in A` ∈ A)
const COMMAND_END_SPACES: [char; 2] = [' ', '\t'];
const IGNORED_COMMANDS: [&str; 21] = [
	"left", "right", "middle", "big", "Big", "bigg", "Bigg", "bigl", "bigr", "Bigl", "Bigr", "biggl", "biggr", "Biggl", "Biggr",
	"displaystyle", "textstyle", "scriptstyle", "scriptscriptstyle", "limits", "nolimits",
];
/// commands whose argument is plain text
const PLAIN_COMMANDS: [&str; 8] = ["text", "textrm", "textnormal", "mathrm", "mathnormal", "mbox", "operatorname", "mathop"];
/// font commands and the block of their characters
const FONT_COMMANDS: [(&str, &str); 15] = [
	("mathbb", "double-struck"), ("mathbf", "bold"), ("textbf", "bold"), ("boldsymbol", "bold"), ("bm", "bold"),
	("mathit", "italic"), ("textit", "italic"), ("emph", "italic"), ("mathcal", "script"), ("mathscr", "script"),
	("mathfrak", "fraktur"), ("mathsf", "sans"), ("textsf", "sans"), ("mathtt", "monospace"), ("texttt", "monospace"),
];
const SCRIPTS: [(char, &str); 2] = [('^', "superscript"), ('_', "subscript")];
const SUPERSCRIPT: &str = "superscript";
/// accent commands and the entity of the combining mark following each character of their argument
const ACCENTS: [(&str, &str); 14] = [
	("hat", "combining-circumflex-accent"), ("widehat", "combining-circumflex-accent"), ("bar", "combining-macron"),
	("overline", "combining-overline"), ("vec", "combining-right-arrow-above"), ("dot", "combining-dot-above"),
	("ddot", "combining-diaeresis"), ("tilde", "combining-tilde"), ("widetilde", "combining-tilde"),
	("acute", "combining-acute-accent"), ("grave", "combining-grave-accent"), ("breve", "combining-breve"),
	("check", "combining-caron"), ("not", "combining-long-solidus-overlay"),
];
const FRACTIONS: [&str; 3] = ["frac", "dfrac", "tfrac"];
const FRACTION_SLASH: &str = "/";
const ROOT: &str = "sqrt";
/// `\sqrt[3]{x}`: the root's index
const OPTIONAL_OPEN: char = '[';
const OPTIONAL_CLOSE: char = ']';

impl Uniscript<'_> {
	/// LaTeX → Unicode and a warning for each command or character without a Unicode counterpart, which stays as written
	pub fn from_latex(&self, latex: &str) -> (String, Vec<Warning>) {
		let (pieces, warnings) = self.latex_pieces(latex);
		(unicode(&pieces), warnings)
	}

	/// LaTeX → uniscript in the LaTeX names (`\Pi` is `\:Pi`, `\mathbb{N}` `<:double-struck N/>`), the rest spelled by
	/// [`Uniscript::to_uniscript`]; the warnings of [`Uniscript::from_latex`]
	pub fn latex_to_uniscript(&self, latex: &str) -> (String, Vec<Warning>) {
		let (pieces, warnings) = self.latex_pieces(latex);
		let mut out = String::new();
		let mut plain = String::new();
		for (position, piece) in pieces.iter().enumerate() {
			let Some(name) = &piece.name else {
				plain += &piece.text;
				continue;
			};
			out += &self.to_uniscript(&std::mem::take(&mut plain));
			// a named piece next spells itself starting with \ or <, which ends a name
			let next = pieces.get(position + 1).and_then(|next| if next.name.is_some() { Some(COMMAND_START) } else { next.text.chars().next() });
			out += &self.short_form(name, out.chars().last(), next).unwrap_or_else(|| self_closed_form(name));
		}
		out += &self.to_uniscript(&plain);
		(out, warnings)
	}

	fn latex_pieces(&self, latex: &str) -> (Vec<Piece>, Vec<Warning>) {
		let mut reader = LatexReader { converter: self, latex, at: 0, warnings: Vec::new() };
		let pieces = reader.group(false);
		(pieces, reader.warnings)
	}
}

/// Text read from LaTeX, and the entity name it was spelled by, if any
#[derive(Clone)]
struct Piece {
	text: String,
	name: Option<String>,
}

fn plain(text: impl Into<String>) -> Vec<Piece> {
	let text = text.into();
	if text.is_empty() { Vec::new() } else { vec![Piece { text, name: None }] }
}

fn named(name: &str, text: &str) -> Piece {
	Piece { text: text.to_string(), name: Some(name.to_string()) }
}

fn unicode(pieces: &[Piece]) -> String {
	pieces.iter().map(|piece| piece.text.as_str()).collect()
}

/// `(a+b)` of a+b, a single character as it is
fn parenthesized(pieces: Vec<Piece>) -> Vec<Piece> {
	if unicode(&pieces).chars().count() > 1 { [plain("("), pieces, plain(")")].concat() } else { pieces }
}

struct LatexReader<'c, 'a> {
	converter: &'c Uniscript<'a>,
	latex: &'c str,
	at: usize,
	warnings: Vec<Warning>,
}

impl LatexReader<'_, '_> {
	fn rest(&self) -> &str {
		&self.latex[self.at..]
	}

	fn next_character(&mut self) -> Option<char> {
		let character = self.rest().chars().next()?;
		self.at += character.len_utf8();
		Some(character)
	}

	fn warn(&mut self, message: String, at: usize) {
		self.warnings.push(Warning { message, at });
	}

	/// The pieces up to the end, or `nested`: up to the `}` closing the group (an unmatched `}` outside stays)
	fn group(&mut self, nested: bool) -> Vec<Piece> {
		let mut out = Vec::new();
		while let Some(character) = self.next_character() {
			let start = self.at - character.len_utf8();
			match character {
				GROUP_CLOSE if nested => break,
				GROUP_OPEN => out.extend(self.group(true)),
				MATH_SHIFT => {}
				COMMAND_START => out.extend(self.command(start)),
				_ => match SCRIPTS.iter().find(|(marker, _)| *marker == character) {
					Some((_, block)) => {
						let argument = unicode(&self.argument());
						out.extend(self.in_block(block, &argument, start));
					}
					None => out.extend(plain(character)),
				},
			}
		}
		out
	}

	/// A command's argument: a group, a command or one character
	fn argument(&mut self) -> Vec<Piece> {
		self.skip_spaces();
		let start = self.at;
		match self.next_character() {
			Some(GROUP_OPEN) => self.group(true),
			Some(COMMAND_START) => self.command(start),
			Some(character) => plain(character),
			None => Vec::new(),
		}
	}

	fn skip_spaces(&mut self) {
		self.at = self.latex.len() - self.rest().trim_start_matches(COMMAND_END_SPACES).len();
	}

	/// `[3]` of `\sqrt[3]{x}`
	fn optional_argument(&mut self) -> Option<String> {
		let inner = self.rest().strip_prefix(OPTIONAL_OPEN)?;
		let close = inner.find(OPTIONAL_CLOSE)?;
		let argument = inner[..close].to_string();
		self.at += 2 * OPTIONAL_OPEN.len_utf8() + close;
		Some(argument)
	}

	/// The command after a backslash at `start`
	fn command(&mut self, start: usize) -> Vec<Piece> {
		let name_length = self.rest().find(|character: char| !character.is_ascii_alphabetic()).unwrap_or(self.rest().len());
		if name_length == 0 {
			return plain(self.symbol_command(start));
		}
		let name = &self.latex[self.at..self.at + name_length];
		self.at += name_length;
		let lookup = |table: &[(&str, &'static str)]| table.iter().find(|(command, _)| *command == name).map(|(_, value)| *value);
		if IGNORED_COMMANDS.contains(&name) {
			self.skip_spaces();
			Vec::new()
		} else if PLAIN_COMMANDS.contains(&name) {
			self.argument()
		} else if let Some(block) = lookup(&FONT_COMMANDS) {
			let argument = unicode(&self.argument());
			self.in_block(block, &argument, start)
		} else if let Some(mark) = lookup(&ACCENTS).and_then(|accent| self.entity(accent)) {
			let argument = unicode(&self.argument());
			let marked = argument.chars().map(|character| if character.is_whitespace() { character.to_string() } else { format!("{character}{mark}") });
			plain(marked.collect::<String>())
		} else if FRACTIONS.contains(&name) {
			let (numerator, denominator) = (self.argument(), self.argument());
			[parenthesized(numerator), plain(FRACTION_SLASH), parenthesized(denominator)].concat()
		} else if let Some(sign) = (name == ROOT).then(|| self.entity(ROOT)).flatten() {
			let index = self.optional_argument().map(|index| self.in_block(SUPERSCRIPT, &index, start)).unwrap_or_default();
			[index, vec![named(ROOT, &sign)], parenthesized(self.argument())].concat()
		} else if let Some(text) = self.entity(name) {
			if text.chars().all(char::is_alphabetic) {
				self.skip_spaces();
			}
			vec![named(name, &text)]
		} else {
			self.warn(format!("no Unicode for the LaTeX command \\{name}"), start);
			plain(&self.latex[start..self.at])
		}
	}

	/// `\(` `\,` `\{` …: a backslash and one character that is no letter
	fn symbol_command(&mut self, start: usize) -> String {
		match self.next_character() {
			None => COMMAND_START.to_string(),
			Some(character) if MATH_DELIMITERS.contains(&character) || character == NEGATIVE_SPACE => String::new(),
			Some(character) if SPACE_COMMANDS.contains(&character) => ' '.to_string(),
			Some(LINE_BREAK) => '\n'.to_string(),
			Some(character) if ESCAPED_CHARACTERS.contains(&character) => character.to_string(),
			Some(character) => {
				self.warn(format!("no Unicode for the LaTeX command \\{character}"), start);
				format!("{COMMAND_START}{character}")
			}
		}
	}

	/// The text of exactly this entity name: no loose reading, `\foo` is no vai-foo ꕽ
	fn entity(&self, name: &str) -> Option<String> {
		self.converter.name(name).filter(|text| !text.is_empty()).map(str::to_string)
	}

	/// Each character of `text` in the block's form (`superscript 2` ²); one without stays plain, with a warning
	fn in_block(&mut self, block: &str, text: &str, at: usize) -> Vec<Piece> {
		let mut out = Vec::new();
		for character in text.chars() {
			let operand = format!("{block} {character}");
			match self.converter.name(&operand).filter(|_| !character.is_whitespace()) {
				Some(form) => out.push(named(&operand, form)),
				None => {
					if !character.is_whitespace() {
						self.warn(format!("no {block} form of {character}"), at);
					}
					out.extend(plain(character));
				}
			}
		}
		out
	}
}
