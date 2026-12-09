//! One test crate for all tests: every tests/*.rs file is a module, so cargo links one test binary instead of one per file.
//! Run one file with `cargo test --test tests <file_stem>::`.

mod aliases_test;
mod algorithmic_names_test;
mod ascii_uniscript_test;
mod egyptian_extended_test;
mod operand_code_points_test;
mod short_names_test;
mod block_readings_test;
mod chinese_test;
mod chunks_test;
mod cli_file_test;
mod code_points_test;
mod entity_names_test;
mod filler_names_test;
mod inline_tags_test;
mod latex_names_test;
mod latex_test;
mod lenient_test;
mod local_entities_test;
mod meta_test;
mod nicknames_test;
mod runtime_index_test;
mod styles_test;
mod uniscript_test;
