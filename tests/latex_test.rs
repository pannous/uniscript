//! LaTeX → Unicode and → uniscript, through the CLI as editors run it (`uniscript --latex`, `uniscript -r --latex`)
use std::process::Command;

fn uniscript(arguments: &[&str]) -> (String, String) {
	let output = Command::new(env!("CARGO_BIN_EXE_uniscript")).args(arguments).output().expect("uniscript runs");
	assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stderr));
	(String::from_utf8(output.stdout).unwrap(), String::from_utf8(output.stderr).unwrap())
}

fn unicode(latex: &str) -> String {
	uniscript(&["--latex", latex]).0
}

#[test]
fn latex_becomes_unicode() {
	assert_eq!(unicode(r"\(\lambda(x:A).\ t(x)\) Function construction"), "λ(x:A). t(x) Function construction\n");
	assert_eq!(unicode(r"\(\Pi(x:A).\ B(x)\)  Function type construction"), "Π(x:A). B(x)  Function type construction\n");
	assert_eq!(unicode(r"$\mathbb{N} \to \mathbb{R}$, x^2, x_{i+1}, \frac{a+b}{2}, \sqrt[3]{y}, \hat{x}"), "ℕ → ℝ, x², xᵢ₊₁, (a+b)/2, ³√y, x̂\n");
	assert_eq!(unicode(r"\forall x \in A, \alpha\beta \lambda x.x \left( a \cdot b \right) \neq \cdots"), "∀ x ∈ A, αβλx.x ( a ⋅ b ) ≠ ⋯\n");
}

#[test]
fn latex_becomes_uniscript_in_its_names() {
	let spelled = |latex: &str| uniscript(&["-r", "--latex", latex]).0;
	assert_eq!(spelled(r"\(\lambda(x:A).\ t(x)\)"), "\\:lambda(x:A). t(x)\n");
	assert_eq!(spelled(r"\mathbb{N} \to x^2 \lambda x"), "<:double-struck N/> \\:to x\\:superscript-2 <:lambda/>x\n");
	assert_eq!(spelled(r"a <: b"), "a <<::> b\n");
}

#[test]
fn unknown_latex_stays_with_a_warning() {
	let (out, warnings) = uniscript(&["--latex", r"\foo{z} x^\#"]);
	assert_eq!(out, "\\fooz x#\n");
	assert!(warnings.contains("no Unicode for the LaTeX command \\foo"), "{warnings}");
	assert!(warnings.contains("no superscript form of #"), "{warnings}");
}
