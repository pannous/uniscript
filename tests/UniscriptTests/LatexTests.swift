// The cases of tests/latex_test.rs (LaTeX → Unicode), run against the Swift port
import XCTest
@testable import Uniscript

final class LatexTests: XCTestCase {
	private func unicode(_ latex: String) -> String { Uniscript.fromLatex(latex).text }

	func testLatexBecomesUnicode() {
		XCTAssertEqual(unicode(#"\(\lambda(x:A).\ t(x)\) Function construction"#), "λ(x:A). t(x) Function construction")
		XCTAssertEqual(unicode(#"\(\Pi(x:A).\ B(x)\)  Function type construction"#), "Π(x:A). B(x)  Function type construction")
		XCTAssertEqual(unicode(#"$\mathbb{N} \to \mathbb{R}$, x^2, x_{i+1}, \frac{a+b}{2}, \sqrt[3]{y}, \hat{x}"#), "ℕ → ℝ, x², xᵢ₊₁, (a+b)/2, ³√y, x̂")
		XCTAssertEqual(unicode(#"\forall x \in A, \alpha\beta \lambda x.x \left( a \cdot b \right) \neq \cdots"#), "∀ x ∈ A, αβλx.x ( a ⋅ b ) ≠ ⋯")
	}

	func testUnknownLatexStaysWithAWarning() {
		let (text, warnings) = Uniscript.fromLatex(##"\foo{z} x^\#"##)
		XCTAssertEqual(text, "\\fooz x#")
		XCTAssertEqual(warnings.map(\.description), ["uniscript: no Unicode for the LaTeX command \\foo at byte 0", "uniscript: no superscript form of # at byte 9"])
	}
}
