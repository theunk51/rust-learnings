use std::io::Write;
use std::process::{Command, Stdio};

fn run_cli(input: &str) -> String {
    let mut child = Command::new(env!("CARGO_BIN_EXE_notebook-cli"))
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .spawn()
        .expect("Failed to start CLI binary");

    child
        .stdin
        .as_mut()
        .unwrap()
        .write_all(input.as_bytes())
        .expect("Failed to write to stdin");

    let output = child.wait_with_output().expect("Failed to read stdout");
    String::from_utf8_lossy(&output.stdout).into_owned()
}

#[test]
fn view_empty_topics_prints_message() {
    // 2 = View a topic's notes, 3 = Quit (in your current menu wiring)
    let out = run_cli("2\n3\n");
    assert!(out.contains("No notes or topics."));
    assert!(out.contains("Goodbye!"));
}

#[test]
fn add_and_view_note_in_topic() {
    // 1 = Add note, topic = "rust", content = "Learn ownership", 2 = View, 1 = pick rust, 3 = Quit
    let out = run_cli("1\nrust\nLearn ownership\n2\n1\n3\n");
    assert!(out.contains("Note added."));
    assert!(out.contains("Topic: rust"));
    assert!(out.contains("1. Learn ownership"));
}

#[test]
fn invalid_menu_option_reprompts() {
    let out = run_cli("9\n3\n");
    assert!(out.contains("Invalid option"));
    assert!(out.contains("Goodbye!"));
}
