// LaTeX → Unicode, the port of src/latex.rs (from_latex; the uniscript spelling latex_to_uniscript is not ported):
// `\(\lambda(x:A).\ t(x)\)` → `λ(x:A). t(x)`. Commands resolve by their exact entity name only.

private let commandStart: Unicode.Scalar = "\\"
private let groupOpen: Unicode.Scalar = "{"
private let groupClose: Unicode.Scalar = "}"
private let mathShift: Unicode.Scalar = "$"
/// `\(` `\)` `\[` `\]`: math needs no marking in Unicode
private let mathDelimiters: Set<Unicode.Scalar> = ["(", ")", "[", "]"]
/// `\ ` `\,` `\;` `\:` `\>`: spaces; `\!`, the negative space, is nothing
private let spaceCommands: Set<Unicode.Scalar> = [" ", ",", ";", ":", ">"]
private let negativeSpace: Unicode.Scalar = "!"
private let lineBreak: Unicode.Scalar = "\\"
/// `\{` `\%` …: the character itself
private let escapedCharacters: Set<Unicode.Scalar> = ["{", "}", "$", "%", "&", "#", "_", "^"]
/// spaces after a command name end it: dropped after a letter (`\lambda x` is λx), kept after a symbol (`\in A` ∈ A)
private let commandEndSpaces: Set<Unicode.Scalar> = [" ", "\t"]
private let ignoredCommands: Set<String> = [
	"left", "right", "middle", "big", "Big", "bigg", "Bigg", "bigl", "bigr", "Bigl", "Bigr", "biggl", "biggr", "Biggl", "Biggr",
	"displaystyle", "textstyle", "scriptstyle", "scriptscriptstyle", "limits", "nolimits",
]
/// commands whose argument is plain text
private let plainCommands: Set<String> = ["text", "textrm", "textnormal", "mathrm", "mathnormal", "mbox", "operatorname", "mathop"]
/// font commands and the block of their characters
private let fontCommands: [String: String] = [
	"mathbb": "double-struck", "mathbf": "bold", "textbf": "bold", "boldsymbol": "bold", "bm": "bold",
	"mathit": "italic", "textit": "italic", "emph": "italic", "mathcal": "script", "mathscr": "script",
	"mathfrak": "fraktur", "mathsf": "sans", "textsf": "sans", "mathtt": "monospace", "texttt": "monospace",
]
private let scripts: [Unicode.Scalar: String] = ["^": "superscript", "_": "subscript"]
private let superscript = "superscript"
/// accent commands and the entity of the combining mark following each character of their argument
private let accents: [String: String] = [
	"hat": "combining-circumflex-accent", "widehat": "combining-circumflex-accent", "bar": "combining-macron",
	"overline": "combining-overline", "vec": "combining-right-arrow-above", "dot": "combining-dot-above",
	"ddot": "combining-diaeresis", "tilde": "combining-tilde", "widetilde": "combining-tilde",
	"acute": "combining-acute-accent", "grave": "combining-grave-accent", "breve": "combining-breve",
	"check": "combining-caron", "not": "combining-long-solidus-overlay",
]
private let fractions: Set<String> = ["frac", "dfrac", "tfrac"]
private let fractionSlash = "/"
private let root = "sqrt"
/// `\sqrt[3]{x}`: the root's index
private let optionalOpen: Unicode.Scalar = "["
private let optionalClose: Unicode.Scalar = "]"

extension Uniscript {
	/// LaTeX → Unicode and a warning for each command or character without a Unicode counterpart, which stays as written
	public func fromLatex(_ latex: String) -> (text: String, warnings: [Warning]) {
		var reader = LatexReader(converter: self, latex: Array(latex.unicodeScalars))
		let text = reader.group(nested: false)
		return (text, reader.warnings)
	}

	public static func fromLatex(_ latex: String) -> (text: String, warnings: [Warning]) {
		standard.fromLatex(latex)
	}
}

private struct LatexReader {
	let converter: Uniscript
	let latex: [Unicode.Scalar]
	var at = 0
	var warnings: [Warning] = []

	init(converter: Uniscript, latex: [Unicode.Scalar]) {
		self.converter = converter
		self.latex = latex
	}

	private var next: Unicode.Scalar? { at < latex.count ? latex[at] : nil }

	private mutating func nextCharacter() -> Unicode.Scalar? {
		defer { if at < latex.count { at += 1 } }
		return next
	}

	/// Warnings count UTF-8 bytes, as the Rust converter's do
	private mutating func warn(_ message: String, _ position: Int) {
		let byte = latex[..<position].reduce(0) { $0 + String($1).utf8.count }
		warnings.append(Warning(message: message, at: byte))
	}

	private func text(_ range: Range<Int>) -> String {
		var out = String.UnicodeScalarView()
		out.append(contentsOf: latex[range])
		return String(out)
	}

	/// The text up to the end, or `nested`: up to the `}` closing the group (an unmatched `}` outside stays)
	mutating func group(nested: Bool) -> String {
		var out = ""
		while let character = nextCharacter() {
			let start = at - 1
			if character == groupClose && nested { break }
			if character == groupOpen {
				out += group(nested: true)
			} else if character == mathShift {
				continue
			} else if character == commandStart {
				out += command(start)
			} else if let block = scripts[character] {
				let argument = argument()
				out += inBlock(block, argument, start)
			} else {
				out.unicodeScalars.append(character)
			}
		}
		return out
	}

	/// A command's argument: a group, a command or one character
	private mutating func argument() -> String {
		skipSpaces()
		let start = at
		switch nextCharacter() {
		case groupOpen?: return group(nested: true)
		case commandStart?: return command(start)
		case let character?: return String(character)
		case nil: return ""
		}
	}

	private mutating func skipSpaces() {
		while let character = next, commandEndSpaces.contains(character) { at += 1 }
	}

	/// `[3]` of `\sqrt[3]{x}`
	private mutating func optionalArgument() -> String? {
		guard next == optionalOpen, let close = latex[at...].firstIndex(of: optionalClose) else { return nil }
		defer { at = close + 1 }
		return text(at + 1..<close)
	}

	/// The command after a backslash at `start`
	private mutating func command(_ start: Int) -> String {
		var end = at
		while end < latex.count, latex[end].isASCII, latex[end].properties.isAlphabetic { end += 1 }
		if end == at { return symbolCommand(start) }
		let name = text(at..<end)
		at = end
		if ignoredCommands.contains(name) {
			skipSpaces()
			return ""
		}
		if plainCommands.contains(name) { return argument() }
		if let block = fontCommands[name] {
			let argument = argument()
			return inBlock(block, argument, start)
		}
		if let mark = accents[name].flatMap(entity) {
			return argument().unicodeScalars.map { $0.properties.isWhitespace ? String($0) : String($0) + mark }.joined()
		}
		if fractions.contains(name) {
			let (numerator, denominator) = (argument(), argument())
			return parenthesized(numerator) + fractionSlash + parenthesized(denominator)
		}
		if name == root, let sign = entity(root) {
			let index = optionalArgument().map { inBlock(superscript, $0, start) } ?? ""
			return index + sign + parenthesized(argument())
		}
		if let text = entity(name) {
			if text.unicodeScalars.allSatisfy(\.properties.isAlphabetic) { skipSpaces() }
			return text
		}
		warn("no Unicode for the LaTeX command \\\(name)", start)
		return text(start..<at)
	}

	/// `\(` `\,` `\{` …: a backslash and one character that is no letter
	private mutating func symbolCommand(_ start: Int) -> String {
		guard let character = nextCharacter() else { return String(commandStart) }
		if mathDelimiters.contains(character) || character == negativeSpace { return "" }
		if spaceCommands.contains(character) { return " " }
		if character == lineBreak { return "\n" }
		if escapedCharacters.contains(character) { return String(character) }
		warn("no Unicode for the LaTeX command \\\(character)", start)
		return String(commandStart) + String(character)
	}

	/// The text of exactly this entity name: no loose reading, `\foo` is no vai-foo ꕽ
	private func entity(_ name: String) -> String? {
		converter.index.get(.names, name).flatMap { $0.isEmpty ? nil : $0 }
	}

	/// Each character of `text` in the block's form (`superscript 2` ²); one without stays plain, with a warning
	private mutating func inBlock(_ block: String, _ text: String, _ position: Int) -> String {
		var out = ""
		for character in text.unicodeScalars {
			if !character.properties.isWhitespace, let form = converter.index.get(.names, "\(block) \(character)") {
				out += form
				continue
			}
			if !character.properties.isWhitespace { warn("no \(block) form of \(character)", position) }
			out.unicodeScalars.append(character)
		}
		return out
	}
}

/// `(a+b)` of a+b, a single character as it is
private func parenthesized(_ text: String) -> String {
	text.unicodeScalars.count > 1 ? "(\(text))" : text
}
