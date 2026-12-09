//! uniscript "<:alpha>"        → α
//! uniscript -r "α"            → \:alpha         (--strict: unsupported characters are errors; --lenient: no errors)
//! uniscript -r --ascii "α "  → \:alpha \:U+E000   (characters without a name by their code point: ASCII only)
//! uniscript --explicit "<:alpha> <:color red A>"   → \:alpha <:color red A/>   (inline tags, which warn, made explicit)
//! echo "<:alpha>" | uniscript → α (stdin when no text is given)
//! uniscript [-r] /path/file.txt → the file's content converted (arguments starting with / are files)
//! uniscript --latex '\(\Pi(x:A).\ B(x)\)'   → Π(x:A). B(x)   (-r --latex: LaTeX → uniscript \:Pi(x:A). B(x))
//! uniscript --html "<:font cuneiform-hittite>𒀭<:/font>"   meta information as <span lang style> instead of TAG sequences
//! ./.uniscript, its parents' and ~/.uniscript add or override names (`virus: 🦠`, format of data/entities/)
//! uniscript names              every name with its text, tab separated (`alpha	α`, blocks `fracture `, `fracture A	𝔄`)
//! uniscript build [entities/] [entities.idx]   rebuild the index from the readable files
//! uniscript check [entities/] [entities.idx]   verify both agree
//! uniscript chunks [entities.idx] [chunks/]    cut the index into chunks loaded on demand (manifest.usxc, <n>.idx)

use std::io::Read;
use std::process::ExitCode;
use uniscript::entities::Entities;
use uniscript::index::{self, Index};

const DEFAULT_ENTITIES: &str = "data/entities";
const DEFAULT_INDEX: &str = "data/entities.idx";
const DEFAULT_CHUNKS: &str = "data/chunks";
const MANIFEST_FILE: &str = "manifest.usxc";
#[cfg(feature = "pack")]
const PACK_FILE: &str = "chunks.pack";
#[cfg(feature = "pack")]
const PACK_COMPRESSION_LEVEL: u8 = 9;
const UNICODE_BLOCKS: &str = "data/sources/Blocks.txt";
const COMMON_CHARACTERS: &str = "data/sources/common.txt";
const REVERSE_FLAGS: [&str; 2] = ["-r", "--reverse"];
const STRICT_FLAG: &str = "--strict";
const HTML_FLAG: &str = "--html";
const LENIENT_FLAG: &str = "--lenient";
const EXPLICIT_FLAG: &str = "--explicit";
const ASCII_FLAG: &str = "--ascii";
const LATEX_FLAG: &str = "--latex";
const FILE_PREFIX: char = '/';
const FLAGS: [&str; 8] = ["-r", "--reverse", STRICT_FLAG, HTML_FLAG, LENIENT_FLAG, EXPLICIT_FLAG, ASCII_FLAG, LATEX_FLAG];

fn main() -> ExitCode {
	let arguments: Vec<String> = std::env::args().skip(1).collect();
	let result = match arguments.first().map(String::as_str) {
		Some("build") => build(path_argument(&arguments, 1, DEFAULT_ENTITIES), path_argument(&arguments, 2, DEFAULT_INDEX)),
		Some("check") => check(path_argument(&arguments, 1, DEFAULT_ENTITIES), path_argument(&arguments, 2, DEFAULT_INDEX)),
		Some("names") => names(),
		Some("chunks") => chunks(path_argument(&arguments, 1, DEFAULT_INDEX), path_argument(&arguments, 2, DEFAULT_CHUNKS)),
		Some("-h" | "--help") => {
			include_str!("main.rs").lines().take_while(|line| line.starts_with("//!")).for_each(|line| println!("{}", &line[4..]));
			Ok(())
		}
		_ => convert(&arguments),
	};
	match result {
		Ok(()) => ExitCode::SUCCESS,
		Err(message) => {
			eprintln!("{message}");
			ExitCode::FAILURE
		}
	}
}

fn path_argument<'a>(arguments: &'a [String], position: usize, default: &'a str) -> &'a str {
	arguments.get(position).map_or(default, String::as_str)
}

fn convert(arguments: &[String]) -> Result<(), String> {
	let reverse = arguments.iter().any(|argument| REVERSE_FLAGS.contains(&argument.as_str()));
	let flag = |wanted: &str| arguments.iter().any(|argument| argument == wanted);
	let strict = flag(STRICT_FLAG);
	let words: Vec<String> = arguments.iter().filter(|argument| !FLAGS.contains(&argument.as_str())).map(|word| file_content_or_word(word)).collect::<Result<_, _>>()?;
	let text = if words.is_empty() {
		let mut input = String::new();
		std::io::stdin().read_to_string(&mut input).map_err(|e| e.to_string())?;
		input
	} else {
		words.join(" ")
	};
	if flag(LATEX_FLAG) {
		let converter = converter();
		let (converted, warnings) = if reverse { converter.latex_to_uniscript(&text) } else { converter.from_latex(&text) };
		if let Some(first) = warnings.first().filter(|_| strict) {
			return Err(first.to_string());
		}
		warnings.iter().for_each(|warning| eprintln!("warning: {warning}"));
		print_line(&if reverse && flag(ASCII_FLAG) { uniscript::ascii_escaped(&converted) } else { converted });
		return Ok(());
	}
	let converted = if reverse && flag(ASCII_FLAG) {
		uniscript::ascii_escaped(&converter().to_uniscript(&text))
	} else if reverse {
		converter().to_uniscript(&text)
	} else if flag(EXPLICIT_FLAG) {
		converter().explicit(&text)
	} else {
		let mode = match (strict, flag(LENIENT_FLAG)) {
			(true, _) => uniscript::WarningMode::Error,
			(_, true) => uniscript::WarningMode::Lenient,
			_ => uniscript::WarningMode::Warn,
		};
		let converter = converter();
		let (mut converted, mut warnings) = converter.convert(&text, mode).map_err(|e| e.to_string())?;
		if flag(HTML_FLAG) {
			let (styled, meta_warnings) = converter.meta_runs(&converted);
			(converted, warnings) = (converter.html(&styled), [warnings, meta_warnings].concat());
			if let Some(first) = warnings.first().filter(|_| strict) {
				return Err(first.to_string());
			}
		}
		warnings.iter().for_each(|warning| eprintln!("warning: {warning}"));
		converted
	};
	print_line(&converted);
	Ok(())
}

/// The output ends with a line break
fn print_line(text: &str) {
	print!("{text}");
	if !text.ends_with('\n') {
		println!();
	}
}

/// The built-in entities with the local `.uniscript` files on top; a broken file warns and is left out
fn converter() -> uniscript::Uniscript<'static> {
	let files = std::env::current_dir().map(|directory| uniscript::local_entity_files(&directory)).unwrap_or_default();
	uniscript::Uniscript::with_local_entities(&files).unwrap_or_else(|message| {
		eprintln!("warning: {message}");
		uniscript::Uniscript::default()
	})
}

fn file_content_or_word(word: &str) -> Result<String, String> {
	if word.starts_with(FILE_PREFIX) {
		std::fs::read_to_string(word).map_err(|e| format!("{word}: {e}"))
	} else {
		Ok(word.to_string())
	}
}

fn build(entities_path: &str, index_path: &str) -> Result<(), String> {
	let bytes = index::build(&Entities::load(entities_path)?);
	std::fs::write(index_path, &bytes).map_err(|e| format!("{index_path}: {e}"))?;
	println!("wrote {index_path} ({} bytes)", bytes.len());
	Ok(())
}

fn check(entities_path: &str, index_path: &str) -> Result<(), String> {
	let entities = Entities::load(entities_path)?;
	let data = std::fs::read(index_path).map_err(|e| format!("{index_path}: {e}"))?;
	let failures = index::check(&entities, &Index::new(&data)?);
	if failures.is_empty() {
		println!("OK: {index_path} agrees with {entities_path}");
		Ok(())
	} else {
		Err(failures.into_iter().take(20).collect::<Vec<_>>().join("\n"))
	}
}

/// For editors' completion: names whose text is on one line
fn names() -> Result<(), String> {
	let converter = converter();
	let mut out = String::new();
	for (name, text) in converter.index().entries(index::Table::Names).filter(|(_, text)| !text.contains(['\n', '\t'])) {
		out += &format!("{name}\t{text}\n");
	}
	print!("{out}");
	Ok(())
}

fn chunks(index_path: &str, directory: &str) -> Result<(), String> {
	let data = std::fs::read(index_path).map_err(|e| format!("{index_path}: {e}"))?;
	let read = |path: &str| std::fs::read_to_string(path).map_err(|e| format!("{path}: {e}"));
	let (block_starts, common) = (index::unicode_block_starts(&read(UNICODE_BLOCKS)?), index::common_characters(&read(COMMON_CHARACTERS)?));
	let plan = index::ChunkPlan { target_size: index::CHUNK_TARGET_SIZE, block_starts: &block_starts, common: &common, common_size: index::COMMON_TARGET_SIZE };
	let (manifest, chunks) = index::chunks(&Index::new(&data)?, &plan);
	let write = |name: String, bytes: &[u8]| {
		let path = std::path::Path::new(directory).join(name);
		std::fs::write(&path, bytes).map_err(|e| format!("{}: {e}", path.display()))
	};
	std::fs::create_dir_all(directory).map_err(|e| format!("{directory}: {e}"))?;
	for entry in std::fs::read_dir(directory).map_err(|e| format!("{directory}: {e}"))?.flatten() {
		if entry.file_name().to_string_lossy().ends_with(".idx") {
			std::fs::remove_file(entry.path()).map_err(|e| format!("{}: {e}", entry.path().display()))?;
		}
	}
	chunks.iter().enumerate().try_for_each(|(number, chunk)| write(format!("{number}.idx"), chunk))?;
	#[cfg(feature = "pack")]
	let manifest = {
		let (pack, offsets) = pack(&chunks);
		write(PACK_FILE.into(), &pack)?;
		[manifest, offsets].concat()
	};
	write(MANIFEST_FILE.into(), &manifest)?;
	let total: usize = chunks.iter().map(Vec::len).sum();
	let common = chunks.last().map_or(0, Vec::len);
	println!("wrote {directory}/{MANIFEST_FILE} ({} bytes) and {} chunks ({total} bytes, the common chunk {} {common} bytes; packed in {directory}/chunks.pack)", manifest.len(), chunks.len(), chunks.len() - 1);
	Ok(())
}

/// chunks.pack, the chunks deflated one after another, and the manifest's last section: where each starts, then the end
#[cfg(feature = "pack")]
fn pack(chunks: &[Vec<u8>]) -> (Vec<u8>, Vec<u8>) {
	let mut pack = Vec::new();
	let mut offsets = Vec::new();
	for chunk in chunks {
		offsets.extend((pack.len() as u32).to_le_bytes());
		pack.extend(miniz_oxide::deflate::compress_to_vec(chunk, PACK_COMPRESSION_LEVEL));
	}
	offsets.extend((pack.len() as u32).to_le_bytes());
	(pack, offsets)
}
